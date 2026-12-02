#include "disco.h"
#include <iostream>
#include <iomanip>

using namespace std;

Bloque::Bloque()
    : ocupado(false),
      id_archivo(-1),
      tipo(TipoBloque::LIBRE),
      siguiente(-1) {}

Disco::Disco(const Configuracion& cfg)
    : tam_disco_bytes(static_cast<long long>(cfg.tam_disco_mb * 1024.0 * 1024.0)),
      tam_bloque_bytes(cfg.tam_bloque_kb * 1024),
      total_bloques(static_cast<int>(tam_disco_bytes / tam_bloque_bytes)),
      bloques_libres(total_bloques),
      bloques_ocupados(0),
      siguiente_id_archivo(1),
      mecanismo(cfg.mecanismo),
      bloques(total_bloques) {}

string nombre_mecanismo(Mecanismo m) {
    if (m == Mecanismo::CONTIGUA) return "contigua";
    if (m == Mecanismo::ENLAZADA) return "enlazada";
    return "indexada";
}

vector<int> Disco::buscar_bloques_libres(int cantidad) const {
    vector<int> encontrados;
    encontrados.reserve(cantidad);
    for (int i = 0; i < total_bloques && static_cast<int>(encontrados.size()) < cantidad; i++) {
        if (!bloques[i].ocupado) {
            encontrados.push_back(i);
        }
    }
    return encontrados;
}

ResultadoCreacion Disco::crear_archivo(long long tamano_bytes, Archivo& archivo_creado) {
    if (mecanismo == Mecanismo::CONTIGUA) {
        return crear_contigua(tamano_bytes, archivo_creado);
    }
    if (mecanismo == Mecanismo::ENLAZADA) {
        return crear_enlazada(tamano_bytes, archivo_creado);
    }
    return crear_indexada(tamano_bytes, archivo_creado);
}

ResultadoCreacion Disco::crear_contigua(long long tamano_bytes, Archivo& archivo_creado) {
    int bloques_necesarios = static_cast<int>((tamano_bytes + tam_bloque_bytes - 1) / tam_bloque_bytes);
    if (bloques_necesarios < 1) bloques_necesarios = 1;

    if (bloques_libres < bloques_necesarios) {
        return ResultadoCreacion::SIN_ESPACIO;
    }

    int inicio = -1;
    int consecutivos = 0;
    for (int i = 0; i < total_bloques; i++) {
        if (!bloques[i].ocupado) {
            if (consecutivos == 0) inicio = i;
            consecutivos++;
            if (consecutivos == bloques_necesarios) break;
        } else {
            consecutivos = 0;
            inicio = -1;
        }
    }

    if (consecutivos < bloques_necesarios) {
        return ResultadoCreacion::FRAGMENTACION_EXTERNA;
    }

    Archivo nuevo;
    nuevo.id = siguiente_id_archivo++;
    nuevo.nombre = "archivo_" + to_string(nuevo.id);
    nuevo.tamano_bytes = tamano_bytes;
    nuevo.bloque_inicio = inicio;

    for (int i = inicio; i < inicio + bloques_necesarios; i++) {
        bloques[i].ocupado = true;
        bloques[i].id_archivo = nuevo.id;
        bloques[i].tipo = TipoBloque::DATOS;
        bloques[i].siguiente = -1;
        bloques[i].punteros.clear();
        nuevo.bloques_datos.push_back(i);
    }

    bloques_libres -= bloques_necesarios;
    bloques_ocupados += bloques_necesarios;
    archivos.push_back(nuevo);
    archivo_creado = nuevo;
    return ResultadoCreacion::OK;
}

ResultadoCreacion Disco::crear_enlazada(long long tamano_bytes, Archivo& archivo_creado) {
    int datos_utiles = tam_bloque_bytes - TAM_PUNTERO;
    int bloques_necesarios = static_cast<int>((tamano_bytes + datos_utiles - 1) / datos_utiles);
    if (bloques_necesarios < 1) bloques_necesarios = 1;

    if (bloques_libres < bloques_necesarios) {
        return ResultadoCreacion::SIN_ESPACIO;
    }

    vector<int> seleccionados = buscar_bloques_libres(bloques_necesarios);

    Archivo nuevo;
    nuevo.id = siguiente_id_archivo++;
    nuevo.nombre = "archivo_" + to_string(nuevo.id);
    nuevo.tamano_bytes = tamano_bytes;
    nuevo.bloque_inicio = seleccionados[0];
    nuevo.bloques_datos = seleccionados;

    for (int k = 0; k < bloques_necesarios; k++) {
        int b = seleccionados[k];
        bloques[b].ocupado = true;
        bloques[b].id_archivo = nuevo.id;
        bloques[b].tipo = TipoBloque::DATOS;
        bloques[b].siguiente = (k + 1 < bloques_necesarios) ? seleccionados[k + 1] : -1;
        bloques[b].punteros.clear();
    }

    bloques_libres -= bloques_necesarios;
    bloques_ocupados += bloques_necesarios;
    archivos.push_back(nuevo);
    archivo_creado = nuevo;
    return ResultadoCreacion::OK;
}

ResultadoCreacion Disco::crear_indexada(long long tamano_bytes, Archivo& archivo_creado) {
    int bloques_datos = static_cast<int>((tamano_bytes + tam_bloque_bytes - 1) / tam_bloque_bytes);
    if (bloques_datos < 1) bloques_datos = 1;

    int cap_un_indice = tam_bloque_bytes / TAM_PUNTERO;
    int bloques_indice = 1;
    int cap_por_indice = cap_un_indice;

    if (bloques_datos > cap_un_indice) {
        cap_por_indice = cap_un_indice - 1;
        bloques_indice = (bloques_datos + cap_por_indice - 1) / cap_por_indice;
    }

    int total_necesarios = bloques_indice + bloques_datos;
    if (bloques_libres < total_necesarios) {
        return ResultadoCreacion::SIN_ESPACIO;
    }

    vector<int> seleccionados = buscar_bloques_libres(total_necesarios);

    Archivo nuevo;
    nuevo.id = siguiente_id_archivo++;
    nuevo.nombre = "archivo_" + to_string(nuevo.id);
    nuevo.tamano_bytes = tamano_bytes;
    nuevo.bloque_inicio = seleccionados[0];

    for (int i = 0; i < bloques_indice; i++) {
        int b = seleccionados[i];
        bloques[b].ocupado = true;
        bloques[b].id_archivo = nuevo.id;
        bloques[b].tipo = TipoBloque::INDICE;
        bloques[b].siguiente = (i + 1 < bloques_indice) ? seleccionados[i + 1] : -1;
        bloques[b].punteros.clear();
        nuevo.bloques_indice.push_back(b);
    }

    for (int i = 0; i < bloques_datos; i++) {
        int b = seleccionados[bloques_indice + i];
        bloques[b].ocupado = true;
        bloques[b].id_archivo = nuevo.id;
        bloques[b].tipo = TipoBloque::DATOS;
        bloques[b].siguiente = -1;
        bloques[b].punteros.clear();
        nuevo.bloques_datos.push_back(b);

        int idx_bloque = i / cap_por_indice;
        bloques[nuevo.bloques_indice[idx_bloque]].punteros.push_back(b);
    }

    bloques_libres -= total_necesarios;
    bloques_ocupados += total_necesarios;
    archivos.push_back(nuevo);
    archivo_creado = nuevo;
    return ResultadoCreacion::OK;
}

bool Disco::eliminar_archivo(int indice_archivo, Archivo& archivo_eliminado) {
    if (indice_archivo < 0 || indice_archivo >= static_cast<int>(archivos.size())) {
        return false;
    }

    archivo_eliminado = archivos[indice_archivo];
    int liberados = 0;

    for (int b : archivo_eliminado.bloques_datos) {
        bloques[b].ocupado = false;
        bloques[b].id_archivo = -1;
        bloques[b].tipo = TipoBloque::LIBRE;
        bloques[b].siguiente = -1;
        bloques[b].punteros.clear();
        liberados++;
    }

    for (int b : archivo_eliminado.bloques_indice) {
        bloques[b].ocupado = false;
        bloques[b].id_archivo = -1;
        bloques[b].tipo = TipoBloque::LIBRE;
        bloques[b].siguiente = -1;
        bloques[b].punteros.clear();
        liberados++;
    }

    bloques_libres += liberados;
    bloques_ocupados -= liberados;
    archivos.erase(archivos.begin() + indice_archivo);
    return true;
}

ResultadoAcceso Disco::acceder_archivo(int indice_archivo, long long posicion_logica) const {
    ResultadoAcceso res = {false, -1, -1, 0};
    if (indice_archivo < 0 || indice_archivo >= static_cast<int>(archivos.size())) {
        return res;
    }

    const Archivo& arch = archivos[indice_archivo];
    if (posicion_logica < 0 || posicion_logica >= arch.tamano_bytes) {
        return res;
    }

    if (mecanismo == Mecanismo::CONTIGUA) {
        int bloque_logico = static_cast<int>(posicion_logica / tam_bloque_bytes);
        res.ok = true;
        res.bloque_logico = bloque_logico;
        res.bloque_fisico = arch.bloque_inicio + bloque_logico;
        res.accesos = 1;
        return res;
    }

    if (mecanismo == Mecanismo::ENLAZADA) {
        int datos_utiles = tam_bloque_bytes - TAM_PUNTERO;
        int bloque_logico = static_cast<int>(posicion_logica / datos_utiles);
        int actual = arch.bloque_inicio;
        int accesos = 1;
        for (int paso = 0; paso < bloque_logico; paso++) {
            actual = bloques[actual].siguiente;
            accesos++;
        }
        res.ok = true;
        res.bloque_logico = bloque_logico;
        res.bloque_fisico = actual;
        res.accesos = accesos;
        return res;
    }

    int bloque_logico = static_cast<int>(posicion_logica / tam_bloque_bytes);
    int idx_actual = arch.bloque_inicio;
    int accesos = 1;
    int restante = bloque_logico;

    while (restante >= static_cast<int>(bloques[idx_actual].punteros.size())) {
        restante -= static_cast<int>(bloques[idx_actual].punteros.size());
        idx_actual = bloques[idx_actual].siguiente;
        accesos++;
    }

    int bloque_fisico = bloques[idx_actual].punteros[restante];
    accesos++;

    res.ok = true;
    res.bloque_logico = bloque_logico;
    res.bloque_fisico = bloque_fisico;
    res.accesos = accesos;
    return res;
}

InfoFragmentacion Disco::calcular_fragmentacion() const {
    InfoFragmentacion info = {bloques_libres, 0, 0, 0, 0.0};

    int hueco_actual = 0;
    for (int i = 0; i < total_bloques; i++) {
        if (!bloques[i].ocupado) {
            if (hueco_actual == 0) info.num_huecos++;
            hueco_actual++;
            if (hueco_actual > info.mayor_hueco) {
                info.mayor_hueco = hueco_actual;
            }
        } else {
            hueco_actual = 0;
        }
    }

    if (mecanismo == Mecanismo::CONTIGUA && bloques_libres > 0 && info.num_huecos > 1) {
        info.bloques_fragmentados = bloques_libres - info.mayor_hueco;
        info.porcentaje = (100.0 * info.bloques_fragmentados) / bloques_libres;
    }

    return info;
}

int Disco::contar_bloques_tipo(TipoBloque tipo) const {
    int total = 0;
    for (int i = 0; i < total_bloques; i++) {
        if (bloques[i].ocupado && bloques[i].tipo == tipo) {
            total++;
        }
    }
    return total;
}

void Disco::mostrar_estado() const {
    double porcentaje = 0.0;
    if (total_bloques > 0) {
        porcentaje = (100.0 * bloques_ocupados) / total_bloques;
    }
    cout << "Disco inicializado (" << nombre_mecanismo(mecanismo) << ")\n";
    cout << "  Tamano total: " << tam_disco_bytes << " bytes ("
         << (tam_disco_bytes / (1024.0 * 1024.0)) << " MB)\n";
    cout << "  Tamano de bloque: " << tam_bloque_bytes << " bytes ("
         << (tam_bloque_bytes / 1024) << " KB)\n";
    cout << "  Total de bloques: " << total_bloques << "\n";
    cout << "  Libres: " << bloques_libres
         << " | Ocupados: " << bloques_ocupados
         << " (" << fixed << setprecision(2) << porcentaje << "%)\n";
}
