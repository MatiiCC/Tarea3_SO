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
      mecanismo(cfg.mecanismo),
      bloques(total_bloques) {}

string nombre_mecanismo(Mecanismo m) {
    if (m == Mecanismo::CONTIGUA) return "contigua";
    if (m == Mecanismo::ENLAZADA) return "enlazada";
    return "indexada";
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
