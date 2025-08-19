#include <stdlib.h>
#include <pthread.h>
#include <stdio.h>

#include "commons/log.h"
#include "commons/string.h"
#include "commons/bitarray.h"
#include "commons/collections/list.h"

#include "swap.h"
#include "config.h"

extern t_log* logger;
static t_bitarray* bit_map;
static pthread_mutex_t mutex_bit_map = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_swap = PTHREAD_MUTEX_INITIALIZER;

static char* path_swap_file;
static long tamanio_swap;
static int cantidad_de_marcos;

static long  _obtener_tamanio_swap();
static void _inicializar_bit_map();
static int _asignar_marco_libre();
static void _liberar_marco(int marco);
static void _retardo_swap();

void inicializar_swap(){
    path_swap_file = obtener_path_swapfile();
    tamanio_swap = 1024 * 1024;
    cantidad_de_marcos = tamanio_swap/obtener_tam_pagina(); 
    
    _obtener_tamanio_swap();

    _inicializar_bit_map();
}

static long _obtener_tamanio_swap(){
    FILE* file = fopen(path_swap_file, "r+");
    
    if(!file){
        log_error(logger, "No se encontro el archivo: %s", path_swap_file);
        free(path_swap_file);
        exit(EXIT_FAILURE);
    }

    fseek(file, 0, SEEK_END);       
    long tamanio = ftell(file); 

    log_debug(logger, "Tamaño del archivo swap.bin: %ld bytes", tamanio);
    
    fclose(file);
    
    return tamanio;
}

static void _inicializar_bit_map(){    
    int bytes_del_bit_map = (cantidad_de_marcos + 7)/8; 
    char* bit_map_ptr = malloc(bytes_del_bit_map);
    bit_map = bitarray_create_with_mode(bit_map_ptr, bytes_del_bit_map, MSB_FIRST);

    for (size_t i = 0; i < cantidad_de_marcos; i++){
        bitarray_clean_bit(bit_map, i);
    } 
}

static int _asignar_marco_libre(){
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

static void _liberar_marco(int marco){
    pthread_mutex_lock(&mutex_bit_map);
    bitarray_clean_bit(bit_map, marco);
    pthread_mutex_unlock(&mutex_bit_map); 
}

t_list* enviar_proceso_a_swap(t_list* contenido_marcos){
    _retardo_swap();
    
    pthread_mutex_lock(&mutex_swap);
    
    FILE* file = fopen(path_swap_file, "r+b");
    
    t_list* marcos_asignados = list_create();
    
    for(int i = 0 ; i < list_size(contenido_marcos); i++){
        void* contenido_marco = list_get(contenido_marcos, i);
        int marco = _asignar_marco_libre();
        
        int* marco_ptr = malloc(sizeof(int));
        *marco_ptr = marco;
        list_add(marcos_asignados, marco_ptr);
        
        fseek(file, marco * obtener_tam_pagina(), SEEK_SET); 
        fwrite(contenido_marco, obtener_tam_pagina(), 1, file);
    }

    fclose(file);

    pthread_mutex_unlock(&mutex_swap);

    return marcos_asignados;
}

t_list* obtener_proceso_swap(t_list* marcos_asignados){
    _retardo_swap();

    pthread_mutex_lock(&mutex_swap);
    
    FILE* file = fopen(path_swap_file, "r+b");
    t_list* contenido_marcos = list_create();
    
    for(int i = 0; i < list_size(marcos_asignados); i++){
        int* marco_ptr = list_get(marcos_asignados, i);
        fseek(file, *marco_ptr*obtener_tam_pagina(), SEEK_SET);
        
        void* buffer = malloc(obtener_tam_pagina());
        fread(buffer, obtener_tam_pagina(), 1, file);
        
        list_add(contenido_marcos, buffer);
        _liberar_marco(*marco_ptr);    
    }

    fclose(file);

    pthread_mutex_unlock(&mutex_swap);
    
    return contenido_marcos;
}

static void _retardo_swap(){
    int ms = obtener_retardo_swap();
    usleep(ms * 1000);                   
}