# Tarea 3: Simulador de Asignación de Archivos
**Sistemas Operativos**  
**Estudiante:** Matías Cáceres  
**Video de demostración:** [Ver en Google Drive](https://drive.google.com/file/d/1KiO8hxvb-YFGUbFpAbm6eJzXlAUi9tMK/view?usp=sharing)

---

## Descripción

Este proyecto implementa un simulador de gestión de almacenamiento secundario en **C++17**, que modela tres mecanismos clásicos de asignación de archivos en disco: **contigua**, **enlazada** e **indexada**.

El programa divide un disco lógico en bloques de tamaño fijo y simula en tiempo real la creación periódica de archivos de tamaño aleatorio, la eliminación de archivos, el acceso a posiciones lógicas y el seguimiento de la fragmentación externa hasta que no sea posible almacenar un nuevo archivo.

---

## Requisitos de Compilación

* Sistema Operativo: Linux / UNIX.
* Compilador: `g++` con soporte para C++17.
* Utilidad de construcción: `make`.

---

## Compilación y Limpieza

El proyecto incluye un `Makefile` configurado con las banderas exigidas (`g++ -Wall -Wextra -std=c++17 -lpthread`):

* **Compilar:**
  ```bash
  make
  ```
  Genera el ejecutable `simulador`.

* **Limpiar binarios y archivos objeto:**
  ```bash
  make clean
  ```

---

## Ejecución y Parámetros

El ejecutable se lanza desde la terminal sin argumentos y solicita la configuración de forma interactiva por entrada estándar:

```bash
./simulador
```

### Parámetros solicitados

1. **Tamaño del disco (MB):** Número decimal positivo (por ejemplo, `1` o `2.5`).
2. **Tamaño de cada bloque (KB):** Entero positivo. Debe ser menor o igual al tamaño del disco y permitir al menos 2 bloques totales.
3. **Mecanismo de asignación:** `contigua`, `enlazada` o `indexada` (también acepta `1`, `2` o `3`).
4. **Tamaño mínimo de archivo (KB):** Entero positivo que no exceda el tamaño total del disco.
5. **Tamaño máximo de archivo (KB):** Entero mayor o igual al mínimo y que no exceda el tamaño del disco.

Cada parámetro se valida al ingresarlo; ante una entrada inválida el programa informa el error y vuelve a solicitar el dato.

### Ejemplo de ejecución

```text
=== Simulador de Asignacion de Archivos ===
Tamaño del disco (MB): 1
Tamaño de cada bloque (KB): 4
Mecanismo de asignacion (contigua / enlazada / indexada): contigua
Tamaño minimo de archivo (KB): 30
Tamaño maximo de archivo (KB): 90
```

Durante la simulación el programa imprime cada evento con su marca de tiempo (`CREAR`, `ELIMINAR`, `ACCESO`) y al finalizar entrega el resumen de estadísticas. Si se presiona `Ctrl+C` (`SIGINT`), la simulación se detiene de forma ordenada y muestra las estadísticas acumuladas hasta ese instante.

---

## Estructura del Proyecto y Funciones Implementadas

El código está separado en tres módulos:

### 1. `disco.h` y `disco.cpp`
Modela la representación lógica del disco, los bloques, los archivos y las operaciones sobre el almacenamiento.

* **`struct Bloque`:** Representa un bloque físico del disco (`ocupado`, `id_archivo`, `tipo` entre `LIBRE`, `DATOS` e `INDICE`, puntero `siguiente` para cadenas enlazadas/índices y vector `punteros` para bloques índice).
* **`struct Archivo`:** Mantiene el seguimiento de cada archivo activo (`id`, `nombre`, `tamano_bytes`, `bloque_inicio`, lista de `bloques_datos` y lista de `bloques_indice`).
* **`Disco::crear_archivo(...)`:** Despacha la creación según el mecanismo seleccionado hacia `crear_contigua`, `crear_enlazada` o `crear_indexada`.
  * **`crear_contigua`:** Busca el primer hueco contiguo suficiente (*First-Fit*). Si hay bloques libres suficientes en total pero ninguno alcanza el tamaño pedido, retorna `ResultadoCreacion::FRAGMENTACION_EXTERNA`.
  * **`crear_enlazada`:** Descuenta 4 bytes por bloque (`TAM_PUNTERO`) para el puntero al siguiente bloque, calcula cuántos bloques se requieren con capacidad útil `tam_bloque - 4` y los enlaza mediante `siguiente`.
  * **`crear_indexada`:** Reserva al menos un bloque índice capaz de almacenar `tam_bloque / 4` punteros. Si el archivo supera esa cantidad de bloques de datos, encadena múltiples bloques índice reservando un puntero por bloque para el enlace al siguiente índice.
* **`Disco::eliminar_archivo(...)`:** Libera todos los bloques de datos e índice pertenecientes al archivo seleccionado y actualiza los contadores de bloques libres y ocupados.
* **`Disco::acceder_archivo(...)`:** Traduce una posición lógica en bytes a su bloque lógico y luego al bloque físico según el mecanismo, devolviendo la cantidad de lecturas de bloque necesarias:
  * Contigua: cálculo directo (`bloque_inicio + bloque_logico`), 1 acceso.
  * Enlazada: recorre los punteros `siguiente` desde `bloque_inicio`, `bloque_logico + 1` accesos.
  * Indexada: lee el bloque índice (o recorre los índices encadenados) y luego accede al bloque de datos correspondiente (`indices_leidos + 1` accesos).
* **`Disco::calcular_fragmentacion()`:** Recorre el disco contando huecos libres contiguos, el tamaño del mayor hueco y, en asignación contigua con más de un hueco, calcula los bloques fragmentados (`bloques_libres - mayor_hueco`) y su porcentaje respecto del espacio libre.

### 2. `simulador.h` y `simulador.cpp`
Controla el ciclo temporal de la simulación, el registro de métricas y la impresión de resultados.

* **`Simulador::ejecutar()`:** Ejecuta el bucle principal usando `std::chrono::steady_clock`. Programa la creación de archivos cada 2 segundos (`t = 2, 4, 6, ...`) y, a partir de los 30 segundos (`t = 30, 35, 40, ...`), la eliminación aleatoria y el acceso lógico aleatorio cada 5 segundos.
* **`Simulador::procesar_creacion(...)`:** Genera un tamaño aleatorio en bytes dentro de `[min_archivo_kb * 1024, max_archivo_kb * 1024]`, invoca `Disco::crear_archivo`, imprime la ubicación de los bloques asignados y detiene la simulación si falla por falta de espacio o fragmentación externa.
* **`Simulador::procesar_eliminacion(...)`:** Selecciona un archivo activo al azar, lo elimina del disco, registra la fragmentación resultante e informa los bloques liberados.
* **`Simulador::procesar_acceso(...)`:** Elige un archivo activo y una posición lógica aleatoria dentro de su tamaño en bytes, consulta `Disco::acceder_archivo`, acumula el costo de acceso y muestra el bloque físico obtenido.
* **`Simulador::registrar_fragmentacion()`:** Mantiene un registro continuo de la fragmentación externa tras cada cambio en el disco para reportar la máxima observada y el promedio al final.
* **`Simulador::mostrar_estadisticas()`:** Imprime el resumen final con motivo de término, duración, utilización del disco (bloques totales/ocupados/libres, datos útiles vs. espacio en punteros/índices), archivos creados/eliminados/activos, fragmentación externa y promedio de accesos a bloques.

### 3. `main.cpp`
Gestiona la lectura y validación de los parámetros de entrada (`leer_configuracion`) e instancia y ejecuta `Simulador`.

---

## Decisiones de Diseño

1. **Tamaño de puntero de 4 bytes (`TAM_PUNTERO = 4`):**  
   Se utiliza un puntero de bloque de 32 bits (4 bytes) tanto para el enlace `siguiente` en asignación enlazada como para las entradas de los bloques índice en asignación indexada. Esto permite calcular explícitamente el sobrecosto de metadatos en bytes y bloques sin depender de la arquitectura del sistema donde se compile.

2. **Soporte para archivos grandes en asignación indexada:**  
   Cuando un archivo requiere más bloques de datos de los que caben en un único bloque índice (`tam_bloque / 4`), se encadenan bloques índice adicionales reservando la última entrada de cada bloque índice como enlace al siguiente. Así no existe un límite artificial de tamaño de archivo por culpa de bloques pequeños.

3. **Estrategia First-Fit y definición de fragmentación externa en contigua:**  
   En asignación contigua se usa *First-Fit* para asignar el primer hueco contiguo donde quepa el archivo. La fragmentación externa se mide como el porcentaje de bloques libres que no forman parte del mayor hueco contiguo disponible (`(bloques_libres - mayor_hueco) / bloques_libres`), y la simulación diferencia explícitamente entre término por falta total de espacio (`SIN_ESPACIO`) y término porque el espacio libre existe pero está fragmentado (`FRAGMENTACION_EXTERNA`).

4. **Planificación temporal con `steady_clock`:**  
   En lugar de acumular `sleep(2)` consecutivos (lo que introduce deriva por el tiempo de impresión y cálculo), cada evento se programa respecto al instante inicial usando `std::chrono::steady_clock`. Las esperas se dividen en intervalos cortos de 50 ms para responder de inmediato ante `SIGINT`.

5. **Manejo de `SIGINT` con `sigaction`:**  
   El manejador de señal únicamente activa una bandera `volatile sig_atomic_t`, evitando llamadas no seguras en contexto de señal y asegurando que el programa siempre muestre estadísticas limpias si se interrumpe manualmente.
