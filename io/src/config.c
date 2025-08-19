#include <stdlib.h>

#include "commons/log.h"
#include "commons/config.h"
#include <commons/string.h>

#include "config.h"

static t_config_io* config;


void inicializar_config(char* path_config){
    t_config* config_temporal = config_create(path_config);
    if (config_temporal == NULL){
        fprintf(stderr, "ERROR: Archivo de configuración no encontrado en: %s\n", path_config);
        exit(EXIT_FAILURE);
        return;
    }

    config = malloc(sizeof(t_config_io));
    config->ip_kernel = string_duplicate(config_get_string_value(config_temporal, "IP_KERNEL"));
    config->puerto_kernel = string_duplicate(config_get_string_value(config_temporal, "PUERTO_KERNEL"));
    config->log_level = string_duplicate(config_get_string_value(config_temporal, "LOG_LEVEL"));
    
    config_destroy(config_temporal);
}

void destruir_config(){
    free(config->ip_kernel);
    free(config->puerto_kernel);
    free(config->log_level);
    free(config);
}


char* obtener_ip_kernel(){
    return config ? config->ip_kernel : NULL;
}

char* obtener_puerto_kernel(){
    return config ? config->puerto_kernel : NULL;
}

char* obtener_log_level(){
    return config ? config->log_level : NULL;
}