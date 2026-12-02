#ifndef SIMULADOR_H
#define SIMULADOR_H

#include "disco.h"
#include <random>
#include <string>

enum class MotivoTermino {
    SIN_ESPACIO,
    FRAGMENTACION_EXTERNA,
    INTERRUMPIDO
};

struct Estadisticas {
    int archivos_creados;
    int archivos_eliminados;
    int total_simulaciones_acceso;
    long long suma_accesos_disco;
    int mediciones_frag;
    double suma_frag_porcentaje;
    double max_frag_porcentaje;
    int max_bloques_fragmentados;
    int max_huecos;
    double duracion_segundos;
    long long tamano_fallido_bytes;
    MotivoTermino motivo;

    Estadisticas();
};

class Simulador {
public:
    Simulador(const Configuracion& cfg);
    void ejecutar();

private:
    Configuracion cfg_;
    Disco disco_;
    Estadisticas stats_;
    std::mt19937_64 rng_;

    void registrar_fragmentacion();
    bool procesar_creacion(int tiempo_s);
    void procesar_eliminacion(int tiempo_s);
    void procesar_acceso(int tiempo_s);
    void imprimir_bloques_archivo(const Archivo& arch) const;
    void mostrar_estadisticas() const;
    int calcular_bloques_requeridos(long long tamano_bytes) const;
};

std::string nombre_motivo(MotivoTermino m);

#endif
