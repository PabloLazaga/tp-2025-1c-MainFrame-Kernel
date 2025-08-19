#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "commons/log.h"

#include "cache.h"
#include "hilo-memoria.h"
#include "mmu.h"
#include "config.h"

typedef struct {
    int pagina;
    char* contenido;
    bool valido;
    bool modificado;
    int uso; // Para CLOCK
} t_entrada_cache;

extern t_log* logger;
static t_entrada_cache* cache;
static int entradas;
static int tam_pag;
static char* algoritmo;
static int puntero_clock;

static void _retardo_cache();
static t_entrada_cache* _buscar_en_cache(int pid, int pagina);
static t_entrada_cache* _agregar_a_cache(int pid, int pagina, char* contenido);
static int _seleccionar_victima();

void inicializar_cache(){
    entradas = obtener_entradas_cache();
    tam_pag = obtener_tam_pag();
    algoritmo = obtener_remplazo_cache();
    puntero_clock = 0;

    if (!entradas){
        log_debug(logger, "Caché deshabilitada (0 entradas)");
        return;
    }

    cache = malloc(sizeof(*cache) * entradas);

    for (int i = 0; i < entradas; i++) {
        cache[i].pagina = -1;
        cache[i].contenido = malloc(tam_pag+1);
        cache[i].valido = false;
        cache[i].modificado = false;
        cache[i].uso = 0;
    }
    
    log_debug(logger, "Caché inicializada: %d entradas, algoritmo %s, retardo %d ms", entradas, obtener_remplazo_cache(), obtener_retardo_cache());
}

bool cache_esta_habilitada(){
    return entradas != 0;
}

void escribir_en_cache(int pid, int pagina, int desplazamiento, char* dato){
    t_entrada_cache* entrada_cache = _buscar_en_cache(pid, pagina);    
    memcpy(entrada_cache->contenido + desplazamiento, dato, strlen(dato));
    entrada_cache->modificado = true;
}

char* leer_en_cache(int pid, int pagina, int desplazamiento, int tamanio_a_leer){
    t_entrada_cache* entrada_cache = _buscar_en_cache(pid, pagina);    
    char* resultado = malloc(tamanio_a_leer + 1);
    resultado[tamanio_a_leer] = '\0';
    memcpy(resultado, entrada_cache->contenido + desplazamiento, tamanio_a_leer);

    return resultado;
}

static t_entrada_cache* _buscar_en_cache(int pid, int pagina){ 
    _retardo_cache(); // mirar --> https://github.com/sisoputnfrba/foro/issues/4758
    
    for (int i = 0; i < entradas; i++) {
        if (cache[i].valido && cache[i].pagina == pagina) {
            cache[i].uso = 1; // Para CLOCK
            log_info(logger, "PID: %d - Cache Hit - Pagina: %d", pid, pagina);
            return &cache[i];
        }
    }

    log_info(logger, "PID: %d - Cache Miss - Pagina: %d", pid, pagina);
    
    int marco = obtener_marco(pid, pagina);
    int direccion_fisica = calcular_direccion_fisica(marco, 0);
    char* contenido_pagina = solicitar_read(pid, direccion_fisica, tam_pag);
    t_entrada_cache* entrada_cache = _agregar_a_cache(pid, pagina, contenido_pagina);
    free(contenido_pagina);

    return entrada_cache;
}

static t_entrada_cache* _agregar_a_cache(int pid, int pagina, char* contenido){
    for (int i = 0; i < entradas; i++) {
        if (!cache[i].valido) {
            cache[i].pagina = pagina;
            memcpy(cache[i].contenido, contenido, tam_pag+1);
            cache[i].valido = true;
            cache[i].modificado = false;
            cache[i].uso = 1;
            log_info(logger, "PID: %d - Cache Add - Pagina: %d", pid, pagina);
            return &cache[i];
        }
    }
    
    int victima = _seleccionar_victima();
    
    // Si la página víctima está modificada, escribirla a memoria
    if (cache[victima].modificado) {
        int marco = obtener_marco(pid, cache[victima].pagina);
        int direccion_fisica = calcular_direccion_fisica(marco, 0);
        solicitar_write(pid, direccion_fisica, cache[victima].contenido);
        log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", pid, cache[victima].pagina, marco);
        //actualizar_pagina_completa(pid, cache[victima].pagina, cache[victima].contenido, cache[victima].marco);
    }
    
    log_info(logger, "PID: %d - Cache Replace: Pagina %d -> Pagina %d", pid, cache[victima].pagina, pagina);

    cache[victima].pagina = pagina;
    memcpy(cache[victima].contenido, contenido, tam_pag+1);
    cache[victima].valido = true;
    cache[victima].modificado = false;
    cache[victima].uso = 1;

    log_info(logger, "PID: %d - Cache Add - Pagina: %d", pid, pagina);

    return &cache[victima];
}


static int _seleccionar_victima() {
    int victima = 0;
    if (strcmp(algoritmo, "CLOCK") == 0) {
        while (true) {
            if (cache[puntero_clock].uso == 0) {
                victima = puntero_clock;
                puntero_clock = (puntero_clock + 1) % entradas;
                return victima;
            } else {
                cache[puntero_clock].uso = 0;
                puntero_clock = (puntero_clock + 1) % entradas;
            }
        }
    } else if (strcmp(algoritmo, "CLOCK-M") == 0) {
        while (true) {
            for (int i = 0; i < entradas; i++) {
                if (cache[puntero_clock].uso == 0 && cache[puntero_clock].modificado == 0) {
                    victima = puntero_clock;
                    puntero_clock = (puntero_clock + 1) % entradas;
                    return victima;
                }
                puntero_clock = (puntero_clock + 1) % entradas;
            }
            for (int i = 0; i < entradas; i++) {
                if (cache[puntero_clock].uso == 0 && cache[puntero_clock].modificado == 1) {
                    victima = puntero_clock;
                    puntero_clock = (puntero_clock + 1) % entradas;
                    return victima;
                } else {
                    cache[puntero_clock].uso = 0;
                }
                puntero_clock = (puntero_clock + 1) % entradas;
            }
            for (int i = 0; i < entradas; i++) {
                cache[i].uso = 0;
            }
        }
    }

    log_error(logger, "Algoritmo de reemplazo desconocido: %s", algoritmo);
    return -1;
}

static void _retardo_cache(){
    int ms = obtener_retardo_cache();
    usleep(ms * 1000);
}

void limpiar_cache(int pid) {
    if (!cache_esta_habilitada()){
        return;
    }
    puntero_clock = 0;
    
    for (int i = 0; i < entradas; i++) {
        if (cache[i].valido && cache[i].modificado) {
            // Escribir páginas modificadas a memor;ia antes de limpiar
            int marco = obtener_marco(pid, cache[i].pagina);
            int direccion_fisica = calcular_direccion_fisica(marco, 0);
            solicitar_write(pid, direccion_fisica, cache[i].contenido);
            log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", pid, cache[i].pagina, marco);
            log_debug(logger, "Caché: Escribiendo página modificada %d a memoria", cache[i].pagina);
            //actualizar_pagina_completa(pid, cache[i].pagina, cache[i].contenido);
        }
        
        cache[i].valido = false;
        cache[i].pagina = -1;
        cache[i].modificado = false;
    }
    
    //log_debug(logger, "Caché limpiada para proceso PID %d", pid);
}



// En cache solo se guarda PAGINA|CONTENIDO
// Si la cache está habilitada, las escrituras y lecturas suceden en el contenido de la página (en la cache) y no en la memoria principal.

// CACHE HIT ---> leemos/escribimos en la cache directamente.
// CACHE MISS --> hacemos un "read" a memoria (del módulo Memoria) para traer una página completa.
//                Cuando el dato vuelve, lo guardamos en la cache y luego realizamos el "read" o "write" sobre la cache.

// Si la página se reemplaza (por ejemplo, en un algoritmo tipo LRU) o finaliza la ejecución del proceso,
// debemos verificar si la página fue modificada ("dirty") para actualizar el contenido en memoria principal.
// Para esto, hacemos un "write" (escritura a memoria) con el contenido de la página en cache.

// Para escribir en memoria necesitamos conocer la dirección física:
//    - Se necesita el número de marco (frame).
//    - Este número de marco puede estar en la TLB (TLB HIT).
//    - Si no está, se solicita acceso a las tablas de páginas (TLB MISS) para obtenerlo.
//    - Con el número de marco y el desplazamiento (offset), se calcula la dirección física.

// ---------------------------------------------
// FUNCIONES DE ACCESO A MEMORIA
// ---------------------------------------------

// solicitar_read:
//   - Envía al módulo Memoria una petición de lectura de una dirección física.
//   - Si se solicita el tamaño completo de una página, Memoria devuelve toda la página.
//   - Esto es importante en caso de CACHE MISS, ya que necesitamos cargar todo el contenido en la cache.
//   - El contenido devuelto incluye un carácter nulo ('\0') al final, 
//     pero este **no debe ser almacenado** en la cache.

// solicitar_write:
//   - Envía al módulo Memoria una petición de escritura de una dirección física.
//   - Si se envía un `char*` del tamaño completo de una página, se reemplazará todo su contenido.
//   - Esto es útil al sincronizar la cache con Memoria (por ejemplo, al reemplazar una página dirty).
//   - Como en la cache no se almacena el '\0', se debe agregar manualmente **antes** de enviar el contenido a memoria,
//     para que Memoria lo interprete correctamente como string si es necesario.