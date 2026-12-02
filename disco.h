#ifndef DISCO_H
#define DISCO_H

#include <string>
#include <vector>

const int TAM_PUNTERO = 4;

enum class Mecanismo {
    CONTIGUA,
    ENLAZADA,
    INDEXADA
};

enum class TipoBloque {
    LIBRE,
    DATOS,
    INDICE
};

struct Configuracion {
    double tam_disco_mb;
    int tam_bloque_kb;
    Mecanismo mecanismo;
    int min_archivo_kb;
    int max_archivo_kb;
};

struct Bloque {
    bool ocupado;
    int id_archivo;
    TipoBloque tipo;
    int siguiente;
    std::vector<int> punteros;

    Bloque();
};

struct Archivo {
    int id;
    std::string nombre;
    long long tamano_bytes;
    int bloque_inicio;
    std::vector<int> bloques_datos;
    std::vector<int> bloques_indice;
};

struct Disco {
    long long tam_disco_bytes;
    int tam_bloque_bytes;
    int total_bloques;
    int bloques_libres;
    int bloques_ocupados;
    Mecanismo mecanismo;
    std::vector<Bloque> bloques;
    std::vector<Archivo> archivos;

    Disco(const Configuracion& cfg);
    void mostrar_estado() const;
};

std::string nombre_mecanismo(Mecanismo m);

#endif
