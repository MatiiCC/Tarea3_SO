#include "simulador.h"
#include <chrono>
#include <csignal>
#include <iomanip>
#include <iostream>
#include <thread>

using namespace std;

static volatile sig_atomic_t g_detener = 0;

static void manejar_sigint(int) {
    g_detener = 1;
}

static void instalar_manejador_sigint() {
    struct sigaction sa;
    sa.sa_handler = manejar_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);
}

static string formatear_lista_bloques(const vector<int>& bloques, const string& sep) {
    if (bloques.empty()) return "[]";
    string res = "[";
    const size_t n = bloques.size();
    if (n <= 10) {
        for (size_t i = 0; i < n; i++) {
            if (i > 0) res += sep;
            res += to_string(bloques[i]);
        }
    } else {
        for (size_t i = 0; i < 5; i++) {
            if (i > 0) res += sep;
            res += to_string(bloques[i]);
        }
        res += sep + "..." + sep + to_string(bloques[n - 2]) + sep + to_string(bloques[n - 1]);
    }
    res += "]";
    return res;
}

Estadisticas::Estadisticas()
    : archivos_creados(0),
      archivos_eliminados(0),
      total_simulaciones_acceso(0),
      suma_accesos_disco(0),
      mediciones_frag(0),
      suma_frag_porcentaje(0.0),
      max_frag_porcentaje(0.0),
      max_bloques_fragmentados(0),
      max_huecos(0),
      duracion_segundos(0.0),
      tamano_fallido_bytes(0),
      motivo(MotivoTermino::SIN_ESPACIO) {}

string nombre_motivo(MotivoTermino m) {
    if (m == MotivoTermino::SIN_ESPACIO) return "Sin espacio suficiente en el disco";
    if (m == MotivoTermino::FRAGMENTACION_EXTERNA) return "Fragmentacion externa impide asignacion contigua";
    return "Interrumpido manualmente por el usuario (SIGINT)";
}

Simulador::Simulador(const Configuracion& cfg)
    : cfg_(cfg),
      disco_(cfg),
      stats_(),
      rng_(random_device{}()) {}

void Simulador::registrar_fragmentacion() {
    InfoFragmentacion info = disco_.calcular_fragmentacion();
    stats_.mediciones_frag++;
    stats_.suma_frag_porcentaje += info.porcentaje;
    if (info.porcentaje > stats_.max_frag_porcentaje) {
        stats_.max_frag_porcentaje = info.porcentaje;
    }
    if (info.bloques_fragmentados > stats_.max_bloques_fragmentados) {
        stats_.max_bloques_fragmentados = info.bloques_fragmentados;
    }
    if (info.num_huecos > stats_.max_huecos) {
        stats_.max_huecos = info.num_huecos;
    }
}

int Simulador::calcular_bloques_requeridos(long long tamano_bytes) const {
    if (disco_.mecanismo == Mecanismo::CONTIGUA) {
        int b = static_cast<int>((tamano_bytes + disco_.tam_bloque_bytes - 1) / disco_.tam_bloque_bytes);
        return b < 1 ? 1 : b;
    }
    if (disco_.mecanismo == Mecanismo::ENLAZADA) {
        int util = disco_.tam_bloque_bytes - TAM_PUNTERO;
        int b = static_cast<int>((tamano_bytes + util - 1) / util);
        return b < 1 ? 1 : b;
    }
    int datos = static_cast<int>((tamano_bytes + disco_.tam_bloque_bytes - 1) / disco_.tam_bloque_bytes);
    if (datos < 1) datos = 1;
    int cap_un_indice = disco_.tam_bloque_bytes / TAM_PUNTERO;
    int indices = 1;
    if (datos > cap_un_indice) {
        int cap_por_indice = cap_un_indice - 1;
        indices = (datos + cap_por_indice - 1) / cap_por_indice;
    }
    return datos + indices;
}

void Simulador::imprimir_bloques_archivo(const Archivo& arch) const {
    if (disco_.mecanismo == Mecanismo::CONTIGUA) {
        int fin = arch.bloque_inicio + static_cast<int>(arch.bloques_datos.size()) - 1;
        cout << "bloques=[" << arch.bloque_inicio << ".." << fin << "] ("
             << arch.bloques_datos.size() << " datos)";
    } else if (disco_.mecanismo == Mecanismo::ENLAZADA) {
        long long bytes_punteros = static_cast<long long>(arch.bloques_datos.size()) * TAM_PUNTERO;
        cout << "inicio=" << arch.bloque_inicio
             << " cadena=" << formatear_lista_bloques(arch.bloques_datos, "->")
             << " (" << arch.bloques_datos.size() << " bloques, " << bytes_punteros << " B punteros)";
    } else {
        cout << "indices=" << formatear_lista_bloques(arch.bloques_indice, ",")
             << " (" << arch.bloques_indice.size() << ")"
             << " datos=" << formatear_lista_bloques(arch.bloques_datos, ",")
             << " (" << arch.bloques_datos.size() << ")";
    }
}

bool Simulador::procesar_creacion(int tiempo_s) {
    long long min_bytes = static_cast<long long>(cfg_.min_archivo_kb) * 1024LL;
    long long max_bytes = static_cast<long long>(cfg_.max_archivo_kb) * 1024LL;
    uniform_int_distribution<long long> dist_tam(min_bytes, max_bytes);
    long long tamano_bytes = dist_tam(rng_);

    Archivo creado;
    ResultadoCreacion res = disco_.crear_archivo(tamano_bytes, creado);
    if (res != ResultadoCreacion::OK) {
        stats_.tamano_fallido_bytes = tamano_bytes;
        stats_.motivo = (res == ResultadoCreacion::SIN_ESPACIO)
                            ? MotivoTermino::SIN_ESPACIO
                            : MotivoTermino::FRAGMENTACION_EXTERNA;
        registrar_fragmentacion();

        InfoFragmentacion frag = disco_.calcular_fragmentacion();
        int req = calcular_bloques_requeridos(tamano_bytes);
        cout << "[t=" << setw(4) << tiempo_s << "s] CREAR FALLIDO | tamano="
             << fixed << setprecision(2) << (tamano_bytes / 1024.0) << " KB ("
             << req << " bloques req.) | libres=" << disco_.bloques_libres
             << " | mayor_hueco=" << frag.mayor_hueco << "\n";
        return false;
    }

    stats_.archivos_creados++;
    registrar_fragmentacion();
    InfoFragmentacion frag = disco_.calcular_fragmentacion();
    double uso_pct = (100.0 * disco_.bloques_ocupados) / disco_.total_bloques;

    cout << "[t=" << setw(4) << tiempo_s << "s] CREAR " << creado.nombre
         << " | " << fixed << setprecision(2) << (creado.tamano_bytes / 1024.0) << " KB ("
         << creado.tamano_bytes << " B) | ";
    imprimir_bloques_archivo(creado);
    cout << " | uso=" << setprecision(1) << uso_pct << "%";
    if (disco_.mecanismo == Mecanismo::CONTIGUA) {
        cout << " | frag_ext=" << setprecision(1) << frag.porcentaje << "% ("
             << frag.num_huecos << " huecos)";
    }
    cout << "\n";
    return true;
}

void Simulador::procesar_eliminacion(int tiempo_s) {
    if (disco_.archivos.empty()) {
        cout << "[t=" << setw(4) << tiempo_s << "s] ELIMINAR omitido (sin archivos activos)\n";
        return;
    }

    uniform_int_distribution<int> dist_idx(0, static_cast<int>(disco_.archivos.size()) - 1);
    int idx = dist_idx(rng_);
    Archivo eliminado;
    if (!disco_.eliminar_archivo(idx, eliminado)) return;

    stats_.archivos_eliminados++;
    registrar_fragmentacion();
    InfoFragmentacion frag = disco_.calcular_fragmentacion();
    int liberados = static_cast<int>(eliminado.bloques_datos.size() + eliminado.bloques_indice.size());

    cout << "[t=" << setw(4) << tiempo_s << "s] ELIMINAR " << eliminado.nombre
         << " | liberados=" << liberados << " bloques"
         << " | libres=" << disco_.bloques_libres << "/" << disco_.total_bloques;
    if (disco_.mecanismo == Mecanismo::CONTIGUA) {
        cout << " | frag_ext=" << fixed << setprecision(1) << frag.porcentaje
             << "% (" << frag.num_huecos << " huecos, mayor=" << frag.mayor_hueco << ")";
    } else {
        cout << " | huecos=" << frag.num_huecos;
    }
    cout << "\n";
}

void Simulador::procesar_acceso(int tiempo_s) {
    if (disco_.archivos.empty()) {
        cout << "[t=" << setw(4) << tiempo_s << "s] ACCESO omitido (sin archivos activos)\n";
        return;
    }

    uniform_int_distribution<int> dist_idx(0, static_cast<int>(disco_.archivos.size()) - 1);
    int idx = dist_idx(rng_);
    const Archivo& arch = disco_.archivos[idx];

    uniform_int_distribution<long long> dist_pos(0, arch.tamano_bytes - 1);
    long long pos_logica = dist_pos(rng_);

    ResultadoAcceso res = disco_.acceder_archivo(idx, pos_logica);
    if (!res.ok) return;

    stats_.total_simulaciones_acceso++;
    stats_.suma_accesos_disco += res.accesos;

    cout << "[t=" << setw(4) << tiempo_s << "s] ACCESO " << arch.nombre
         << " | pos_logica=" << pos_logica << " B (bloque_logico=" << res.bloque_logico << ")"
         << " -> bloque_fisico=" << res.bloque_fisico
         << " | accesos=" << res.accesos << "\n";
}

void Simulador::ejecutar() {
    g_detener = 0;
    instalar_manejador_sigint();

    cout << "\n";
    disco_.mostrar_estado();
    cout << "  Rango de archivos: " << cfg_.min_archivo_kb << " KB - "
         << cfg_.max_archivo_kb << " KB\n";
    cout << "\nIniciando simulacion (Ctrl+C para detener manualmente)...\n\n";

    auto inicio = chrono::steady_clock::now();
    int proximo_creacion = 2;
    int proximo_periodico = 30;
    bool activo = true;

    while (activo && !g_detener) {
        int objetivo_s = (proximo_creacion < proximo_periodico) ? proximo_creacion : proximo_periodico;
        auto instante_objetivo = inicio + chrono::seconds(objetivo_s);

        while (!g_detener && chrono::steady_clock::now() < instante_objetivo) {
            auto restante = instante_objetivo - chrono::steady_clock::now();
            auto pausa = chrono::milliseconds(50);
            if (restante < pausa) {
                this_thread::sleep_for(restante);
            } else {
                this_thread::sleep_for(pausa);
            }
        }

        if (g_detener) {
            stats_.motivo = MotivoTermino::INTERRUMPIDO;
            break;
        }

        if (objetivo_s == proximo_creacion) {
            if (!procesar_creacion(objetivo_s)) {
                activo = false;
                break;
            }
            proximo_creacion += 2;
        }

        if (activo && !g_detener && objetivo_s == proximo_periodico) {
            procesar_eliminacion(objetivo_s);
            procesar_acceso(objetivo_s);
            proximo_periodico += 5;
        }
    }

    auto fin = chrono::steady_clock::now();
    stats_.duracion_segundos = chrono::duration<double>(fin - inicio).count();
    mostrar_estadisticas();
}

void Simulador::mostrar_estadisticas() const {
    InfoFragmentacion frag = disco_.calcular_fragmentacion();
    int bloques_datos = disco_.contar_bloques_tipo(TipoBloque::DATOS);
    int bloques_indice = disco_.contar_bloques_tipo(TipoBloque::INDICE);
    double uso_pct = disco_.total_bloques > 0
                         ? (100.0 * disco_.bloques_ocupados) / disco_.total_bloques
                         : 0.0;

    long long bytes_datos_activos = 0;
    for (const Archivo& a : disco_.archivos) {
        bytes_datos_activos += a.tamano_bytes;
    }

    long long bytes_overhead = 0;
    if (disco_.mecanismo == Mecanismo::ENLAZADA) {
        bytes_overhead = static_cast<long long>(bloques_datos) * TAM_PUNTERO;
    } else if (disco_.mecanismo == Mecanismo::INDEXADA) {
        bytes_overhead = static_cast<long long>(bloques_indice) * disco_.tam_bloque_bytes;
    }

    long long bytes_asignados = static_cast<long long>(disco_.bloques_ocupados) * disco_.tam_bloque_bytes;
    double overhead_pct = bytes_asignados > 0
                              ? (100.0 * bytes_overhead) / bytes_asignados
                              : 0.0;

    double promedio_frag = stats_.mediciones_frag > 0
                               ? stats_.suma_frag_porcentaje / stats_.mediciones_frag
                               : 0.0;

    double promedio_accesos = stats_.total_simulaciones_acceso > 0
                                  ? static_cast<double>(stats_.suma_accesos_disco) / stats_.total_simulaciones_acceso
                                  : 0.0;

    cout << "\n=== Estadisticas Finales de la Simulacion ===\n";
    cout << "Mecanismo: " << nombre_mecanismo(disco_.mecanismo) << "\n";
    cout << "Motivo de termino: " << nombre_motivo(stats_.motivo) << "\n";
    if (stats_.motivo != MotivoTermino::INTERRUMPIDO) {
        cout << "  Archivo que detuvo la simulacion: "
             << fixed << setprecision(2) << (stats_.tamano_fallido_bytes / 1024.0)
             << " KB (" << stats_.tamano_fallido_bytes << " bytes)\n";
    }
    cout << "Duracion total: " << fixed << setprecision(2) << stats_.duracion_segundos << " s\n";

    cout << "\nUtilizacion del disco:\n";
    cout << "  Bloques totales: " << disco_.total_bloques
         << " (" << (disco_.tam_disco_bytes / (1024.0 * 1024.0)) << " MB, bloque de "
         << (disco_.tam_bloque_bytes / 1024) << " KB)\n";
    cout << "  Bloques ocupados: " << disco_.bloques_ocupados
         << " / " << disco_.total_bloques << " (" << setprecision(2) << uso_pct << "%)\n";
    cout << "  Bloques libres: " << disco_.bloques_libres << "\n";
    cout << "  Desglose de bloques: " << bloques_datos << " de datos, "
         << bloques_indice << " de indice\n";
    cout << "  Datos utiles almacenados: " << setprecision(2) << (bytes_datos_activos / 1024.0)
         << " KB (" << bytes_datos_activos << " bytes)\n";
    cout << "  Espacio en punteros/indices: " << setprecision(2) << (bytes_overhead / 1024.0)
         << " KB (" << bytes_overhead << " bytes, " << setprecision(2) << overhead_pct
         << "% del espacio asignado)\n";

    cout << "\nArchivos:\n";
    cout << "  Creados: " << stats_.archivos_creados << "\n";
    cout << "  Eliminados: " << stats_.archivos_eliminados << "\n";
    cout << "  Activos al finalizar: " << disco_.archivos.size() << "\n";

    cout << "\nFragmentacion externa:\n";
    cout << "  Huecos libres al finalizar: " << frag.num_huecos
         << " (mayor hueco contiguo: " << frag.mayor_hueco << " bloques)\n";
    cout << "  Bloques fragmentados al finalizar: " << frag.bloques_fragmentados
         << " (" << setprecision(2) << frag.porcentaje << "% de los bloques libres)\n";
    cout << "  Maxima observada: " << setprecision(2) << stats_.max_frag_porcentaje
         << "% (max bloques fragmentados: " << stats_.max_bloques_fragmentados
         << ", max huecos: " << stats_.max_huecos << ")\n";
    cout << "  Promedio durante la simulacion: " << setprecision(2) << promedio_frag << "%\n";

    cout << "\nAccesos a bloques:\n";
    cout << "  Accesos simulados: " << stats_.total_simulaciones_acceso << "\n";
    if (stats_.total_simulaciones_acceso > 0) {
        cout << "  Total de lecturas de bloque: " << stats_.suma_accesos_disco << "\n";
        cout << "  Promedio de accesos por localizacion: " << setprecision(2)
             << promedio_accesos << "\n";
    } else {
        cout << "  Promedio de accesos por localizacion: N/A (la simulacion termino antes de los 30 s)\n";
    }
}
