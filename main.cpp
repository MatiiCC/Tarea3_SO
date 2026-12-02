#include "simulador.h"
#include <iostream>
#include <string>
#include <algorithm>
#include <cctype>

using namespace std;

static string trim(const string& s) {
    size_t inicio = s.find_first_not_of(" \t\r\n");
    if (inicio == string::npos) return "";
    size_t fin = s.find_last_not_of(" \t\r\n");
    return s.substr(inicio, fin - inicio + 1);
}

static bool leer_double(const string& prompt, double& valor) {
    string linea;
    while (true) {
        cout << prompt;
        if (!getline(cin, linea)) return false;
        linea = trim(linea);
        try {
            size_t pos = 0;
            double v = stod(linea, &pos);
            if (pos != linea.size() || v <= 0.0) {
                cout << "[ERROR] Ingrese un numero positivo valido.\n";
                continue;
            }
            valor = v;
            return true;
        } catch (...) {
            cout << "[ERROR] Ingrese un numero positivo valido.\n";
        }
    }
}

static bool leer_entero(const string& prompt, int& valor) {
    string linea;
    while (true) {
        cout << prompt;
        if (!getline(cin, linea)) return false;
        linea = trim(linea);
        try {
            size_t pos = 0;
            int v = stoi(linea, &pos);
            if (pos != linea.size() || v <= 0) {
                cout << "[ERROR] Ingrese un entero positivo valido.\n";
                continue;
            }
            valor = v;
            return true;
        } catch (...) {
            cout << "[ERROR] Ingrese un entero positivo valido.\n";
        }
    }
}

static bool leer_mecanismo(Mecanismo& mec) {
    string linea;
    while (true) {
        cout << "Mecanismo de asignacion (contigua / enlazada / indexada): ";
        if (!getline(cin, linea)) return false;
        linea = trim(linea);
        transform(linea.begin(), linea.end(), linea.begin(),
                  [](unsigned char c) { return tolower(c); });

        if (linea == "contigua" || linea == "1") {
            mec = Mecanismo::CONTIGUA;
            return true;
        }
        if (linea == "enlazada" || linea == "2") {
            mec = Mecanismo::ENLAZADA;
            return true;
        }
        if (linea == "indexada" || linea == "3") {
            mec = Mecanismo::INDEXADA;
            return true;
        }
        cout << "[ERROR] Mecanismo invalido. Opciones: contigua, enlazada o indexada.\n";
    }
}

static bool leer_configuracion(Configuracion& cfg) {
    cout << "=== Simulador de Asignacion de Archivos ===\n";

    if (!leer_double("Tamano del disco (MB): ", cfg.tam_disco_mb)) {
        return false;
    }

    long long disco_bytes = static_cast<long long>(cfg.tam_disco_mb * 1024.0 * 1024.0);
    while (true) {
        if (!leer_entero("Tamano de cada bloque (KB): ", cfg.tam_bloque_kb)) {
            return false;
        }
        long long bloque_bytes = static_cast<long long>(cfg.tam_bloque_kb) * 1024LL;
        if (bloque_bytes > disco_bytes) {
            cout << "[ERROR] El tamano de bloque no puede ser mayor al tamano del disco.\n";
            continue;
        }
        if (disco_bytes / bloque_bytes < 2) {
            cout << "[ERROR] El disco debe tener al menos 2 bloques.\n";
            continue;
        }
        break;
    }

    if (!leer_mecanismo(cfg.mecanismo)) {
        return false;
    }

    while (true) {
        if (!leer_entero("Tamano minimo de archivo (KB): ", cfg.min_archivo_kb)) {
            return false;
        }
        if (static_cast<long long>(cfg.min_archivo_kb) * 1024LL > disco_bytes) {
            cout << "[ERROR] El tamano minimo excede el tamano del disco.\n";
            continue;
        }
        break;
    }

    while (true) {
        if (!leer_entero("Tamano maximo de archivo (KB): ", cfg.max_archivo_kb)) {
            return false;
        }
        if (cfg.max_archivo_kb < cfg.min_archivo_kb) {
            cout << "[ERROR] El tamano maximo debe ser mayor o igual al minimo ("
                 << cfg.min_archivo_kb << " KB).\n";
            continue;
        }
        if (static_cast<long long>(cfg.max_archivo_kb) * 1024LL > disco_bytes) {
            cout << "[ERROR] El tamano maximo excede el tamano del disco.\n";
            continue;
        }
        break;
    }

    return true;
}

int main() {
    Configuracion cfg;
    if (!leer_configuracion(cfg)) {
        cerr << "[ERROR] Entrada interrumpida.\n";
        return 1;
    }

    Simulador sim(cfg);
    sim.ejecutar();
    return 0;
}
