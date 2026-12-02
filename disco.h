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

enum class ResultadoCreacion {
    OK,
    SIN_ESPACIO,
    FRAGMENTACION_EXTERNA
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

struct ResultadoAcceso {
    bool ok;
    int bloque_logico;
    int bloque_fisico;
    int accesos;
};

struct InfoFragmentacion {
    int bloques_libres;
    int mayor_hueco;
    int num_huecos;
    int bloques_fragmentados;
    double porcentaje;
};

struct Disco {
    long long tam_disco_bytes;
    int tam_bloque_bytes;
    int total_bloques;
    int bloques_libres;
    int bloques_ocupados;
    int siguiente_id_archivo;
    Mecanismo mecanismo;
    std::vector<Bloque> bloques;
    std::vector<Archivo> archivos;

    Disco(const Configuracion& cfg);

    ResultadoCreacion crear_archivo(long long tamano_bytes, Archivo& archivo_creado);
    bool eliminar_archivo(int indice_archivo, Archivo& archivo_eliminado);
    ResultadoAcceso acceder_archivo(int indice_archivo, long long posicion_logica) const;
    InfoFragmentacion calcular_fragmentacion() const;
    int contar_bloques_tipo(TipoBloque tipo) const;
    void mostrar_estado() const;

private:
    ResultadoCreacion crear_contigua(long long tamano_bytes, Archivo& archivo_creado);
    ResultadoCreacion crear_enlazada(long long tamano_bytes, Archivo& archivo_creado);
    ResultadoCreacion crear_indexada(long long tamano_bytes, Archivo& archivo_creado);
    std::vector<int> buscar_bloques_libres(int cantidad) const;
};

std::string nombre_mecanismo(Mecanismo m);

#endif
