#include <stdlib.h>

#include "commons/config.h"
#include <commons/log.h>
#include <commons/string.h>

#include "config.h"
typedef struct {
    char* puerto_escucha;
    int tam_memoria; 
    int tam_pagina;
    int entradas_por_tabla;
    int cantidad_niveles;
    int retardo_memoria;
    char* path_swapfile;
    int retardo_swap;
    char* log_level;
    char* dump_path;
    char* path_instrucciones;
} t_config_memoria;

static t_config_memoria* config;

void inicializar_config(char* path_config){
    t_config* config_temporal = config_create(path_config);
    if (config_temporal == NULL){
        fprintf(stderr, "ERROR: Archivo de configuración no encontrado en: %s\n", path_config);
        exit(EXIT_FAILURE);
        return;
    }

    config = malloc(sizeof(t_config_memoria));
    config->puerto_escucha = string_duplicate(config_get_string_value(config_temporal, "PUERTO_ESCUCHA"));
    config->tam_memoria = config_get_int_value(config_temporal, "TAM_MEMORIA");
    config->tam_pagina = config_get_int_value(config_temporal, "TAM_PAGINA");
    config->entradas_por_tabla = config_get_int_value(config_temporal, "ENTRADAS_POR_TABLA");
    config->cantidad_niveles = config_get_int_value(config_temporal, "CANTIDAD_NIVELES");
    config->retardo_memoria = config_get_int_value(config_temporal, "RETARDO_MEMORIA");
    config->path_swapfile = string_duplicate(config_get_string_value(config_temporal, "PATH_SWAPFILE"));
    config->retardo_swap = config_get_int_value(config_temporal, "RETARDO_SWAP");
    config->log_level = string_duplicate(config_get_string_value(config_temporal, "LOG_LEVEL"));
    config->dump_path = string_duplicate(config_get_string_value(config_temporal, "DUMP_PATH"));
    config->path_instrucciones = string_duplicate(config_get_string_value(config_temporal, "PATH_INSTRUCCIONES"));

    config_destroy(config_temporal);
}

void destruir_config(){
    free(config->puerto_escucha);
    free(config->path_swapfile);
    free(config->log_level);
    free(config->dump_path);
    free(config->path_instrucciones);
    free(config);
}

char* obtener_puerto_escucha(){
    return config ? config->puerto_escucha : NULL;
}

int obtener_tam_memoria(){
    return config ? config->tam_memoria : 0;
}

int obtener_tam_pagina(){
    return config ? config->tam_pagina : 0;
}

int obtener_entradas_por_tabla(){
    return config ? config->entradas_por_tabla : 0;
}

int obtener_cantidad_niveles(){
    return config ? config->cantidad_niveles : 0;
}

int obtener_retardo_memoria(){
    return config ? config->retardo_memoria : 0;
}

char* obtener_path_swapfile(){
    return config ? config->path_swapfile : NULL;
}

int obtener_retardo_swap(){
    return config ? config->retardo_swap : 0;
}

char* obtener_log_level(){
    return config ? config->log_level : NULL;
}

char* obtener_dump_path(){
    return config ? config->dump_path : NULL;
}

char* obtener_path_instrucciones(){
    return config ? config->path_instrucciones : NULL;
}
        