#include <stdlib.h>
#include <pthread.h>

#include "commons/collections/list.h"
#include "commons/bitarray.h"

#include "paginacion.h"
#include "config.h"
#include "memoria.h"
#include "metricas.h"
#include "proceso.h"

typedef struct  {
    int marco;
    t_list* siguiente_nivel;
} t_entrada_pagina;

static t_bitarray* bit_map;
static pthread_mutex_t mutex_bit_map = PTHREAD_MUTEX_INITIALIZER;

static t_list* _crear_tabla(int nivel);
static t_entrada_pagina* _crear_entrada(int nivel_actual);
static void _asignar_marcos(t_list* tabla, int nivel_actual, int* paginas_restantes);
static int _asignar_marco_libre();
static void _liberar_tabla(t_list* tabla, int nivel_actual);
static void _liberar_marco(int marco);
static void _recorrer_tabla(t_list* tabla, int nivel_actual, t_list* marcos);

void inicializar_bit_map(){
    int tam_memoria = obtener_tam_memoria();
    int tam_pagina = obtener_tam_pagina();
    
    int cantidad_de_marcos = tam_memoria/tam_pagina; 
    
    int bytes_del_bit_map = (cantidad_de_marcos + 7)/8; 
    char* bit_map_ptr = malloc(bytes_del_bit_map);
    bit_map = bitarray_create_with_mode(bit_map_ptr, bytes_del_bit_map, MSB_FIRST);

    for (size_t i = 0; i < cantidad_de_marcos; i++) {
        bitarray_clean_bit(bit_map, i);
    } 
}

t_list* inicializar_paginacion(int tamanio){
    t_list* tabla_raiz = _crear_tabla(0);

   int paginas = (tamanio + obtener_tam_pagina() - 1) / obtener_tam_pagina();

    _asignar_marcos(tabla_raiz, 0, &paginas);

    return tabla_raiz;
}

static t_list* _crear_tabla(int nivel){
    t_list* tabla = list_create();
    for (int i = 0; i < obtener_entradas_por_tabla(); i++) {
        t_entrada_pagina* entrada = _crear_entrada(nivel); 
        list_add(tabla, entrada);
    }
    return tabla;
}

static t_entrada_pagina* _crear_entrada(int nivel_actual){
    t_entrada_pagina* entrada = malloc(sizeof(*entrada));
    entrada->marco = -1;                     
    entrada->siguiente_nivel = NULL;         

    if (nivel_actual < obtener_cantidad_niveles() - 1) {
        entrada->siguiente_nivel = _crear_tabla(nivel_actual + 1);
    }

    return entrada;
}

static void _asignar_marcos(t_list* tabla, int nivel_actual, int* paginas_restantes){
    int entradas = obtener_entradas_por_tabla();
    int nivel = obtener_cantidad_niveles();

    for (int i = 0; i < entradas && *paginas_restantes > 0; i++) {
        t_entrada_pagina* entrada = list_get(tabla, i);

        if (nivel_actual == nivel - 1) {
            if (entrada->marco == -1) {
                entrada->marco = _asignar_marco_libre();
                (*paginas_restantes)--;
            }
        } else {
            _asignar_marcos(entrada->siguiente_nivel, nivel_actual + 1, paginas_restantes);
        }
    }
}

static int _asignar_marco_libre(){
    int tam_memoria = obtener_tam_memoria();
    int tam_pagina = obtener_tam_pagina();
    
    int cantidad_de_marcos = tam_memoria/tam_pagina; 

    pthread_mutex_lock(&mutex_bit_map);
    for (int i = 0; i < cantidad_de_marcos; i++) {
        if (!bitarray_test_bit(bit_map, i)) {
            bitarray_set_bit(bit_map, i);
            pthread_mutex_unlock(&mutex_bit_map); 
            return i;
        }
    }
    
    pthread_mutex_unlock(&mutex_bit_map); 

    return -1;
}

void liberar_paginacion(t_list* tabla_raiz){
   if (tabla_raiz == NULL){
    return;
   }
   
    _liberar_tabla(tabla_raiz, 0);
}

static void _liberar_tabla(t_list* tabla, int nivel_actual){
    int cantidad_niveles = obtener_cantidad_niveles();

    for (int i = 0; i < list_size(tabla); i++) {
        t_entrada_pagina* entrada = list_get(tabla, i);
        if (nivel_actual == cantidad_niveles - 1) {
            if (entrada->marco != -1) {
                _liberar_marco(entrada->marco);
            }
        } else if (entrada->siguiente_nivel != NULL) {
            _liberar_tabla(entrada->siguiente_nivel, nivel_actual + 1);
            entrada->siguiente_nivel = NULL;
        }

        free(entrada);  
    }

    list_destroy(tabla);  
}

static void _liberar_marco(int marco){
    pthread_mutex_lock(&mutex_bit_map);
    bitarray_clean_bit(bit_map, marco);
    pthread_mutex_unlock(&mutex_bit_map); 
}

int obtener_marco(t_list* tabla_raiz, int* entradas, t_metricas* metricas){
    t_entrada_pagina* entrada = list_get(tabla_raiz, entradas[0]);
    retardo_memoria();

    actualizar_acceso_tabla_de_paginas(metricas);
    
    for (int i = 1; i < obtener_cantidad_niveles(); i++) {
        t_list* tabla_siguiente_nivel = entrada->siguiente_nivel;
        entrada = list_get(tabla_siguiente_nivel, entradas[i]);
        retardo_memoria(); 
        actualizar_acceso_tabla_de_paginas(metricas);
    }

    return entrada->marco;
}

t_list* obtener_marcos(t_list* tabla_raiz){
    t_list* marcos = list_create();

    int nivel_actual = 0;
    _recorrer_tabla(tabla_raiz, nivel_actual, marcos);

    return marcos;
}

static void _recorrer_tabla(t_list* tabla, int nivel_actual, t_list* marcos){
    int niveles = obtener_cantidad_niveles();
    int entradas = obtener_entradas_por_tabla();

    for (int i = 0; i < entradas; i++) {
        t_entrada_pagina* entrada = list_get(tabla, i);
        if (nivel_actual == niveles - 1 && entrada->marco != -1) {
            int* marco_copiado = malloc(sizeof(*marco_copiado)); 
            *marco_copiado = entrada->marco;
            list_add(marcos, marco_copiado);
        } else if (entrada->siguiente_nivel != NULL) {
            _recorrer_tabla(entrada->siguiente_nivel, nivel_actual + 1, marcos);
        }
    }
}