#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "commons/config.h"

#include "config.h"
struct t_config_cpu {
    char* ip_memoria;
    char* puerto_memoria; 
    char* ip_kernel;
    char* puerto_kernel_dispatch;
    char* puerto_kernel_interrupt;
    int entradas_tlb;
    char* remplazo_tlb;
    int entradas_cache;
    char* remplazo_cache;
    int retardo_cache;
    char* log_level;
};

static struct t_config_cpu* config;

void inicializar_config(char* path_config){
    t_config* config_temporal = config_create(path_config);
    if (config_temporal == NULL){
        printf("ERROR: Archivo de configuración no encontrado en: %s\n", path_config);
        exit(EXIT_FAILURE);
        return;
    }

    config = malloc(sizeof(*config));
    config->ip_memoria = strdup(config_get_string_value(config_temporal, "IP_MEMORIA"));
    config->puerto_memoria = strdup(config_get_string_value(config_temporal, "PUERTO_MEMORIA"));
    config->ip_kernel = strdup(config_get_string_value(config_temporal, "IP_KERNEL"));
    config->puerto_kernel_dispatch = strdup(config_get_string_value(config_temporal, "PUERTO_KERNEL_DISPATCH"));
    config->puerto_kernel_interrupt = strdup(config_get_string_value(config_temporal, "PUERTO_KERNEL_INTERRUPT"));
    config->entradas_tlb = config_get_int_value(config_temporal, "ENTRADAS_TLB");
    config->remplazo_tlb = strdup(config_get_string_value(config_temporal, "REEMPLAZO_TLB"));
    config->entradas_cache = config_get_int_value(config_temporal, "ENTRADAS_CACHE");
    config->remplazo_cache = strdup(config_get_string_value(config_temporal, "REEMPLAZO_CACHE"));
    config->retardo_cache = config_get_int_value(config_temporal, "RETARDO_CACHE");
    config->log_level = strdup(config_get_string_value(config_temporal, "LOG_LEVEL"));
    config_destroy(config_temporal);
}

void destruir_config() {
    if (!config) return;

    free(config->ip_memoria);
    free(config->puerto_memoria);
    free(config->ip_kernel);
    free(config->puerto_kernel_dispatch);
    free(config->puerto_kernel_interrupt);
    free(config->remplazo_tlb);
    free(config->remplazo_cache);
    free(config->log_level);

    free(config);
    config = NULL;
}

char* obtener_ip_memoria() {
    return config ? config->ip_memoria : NULL;
}

char* obtener_puerto_memoria() {
    return config ? config->puerto_memoria : NULL;
}

char* obtener_ip_kernel() {
    return config ? config->ip_kernel : NULL;
}

char* obtener_puerto_kernel_dispatch() {
    return config ? config->puerto_kernel_dispatch : NULL;
}

char* obtener_puerto_kernel_interrupt() {
    return config ? config->puerto_kernel_interrupt : NULL;
}

int obtener_entradas_tlb() {
    return config ? config->entradas_tlb : -1;
}

char* obtener_remplazo_tlb() {
    return config ? config->remplazo_tlb : NULL;
}

int obtener_entradas_cache() {
    return config ? config->entradas_cache : -1;
}

char* obtener_remplazo_cache() {
    return config ? config->remplazo_cache : NULL;
}

int obtener_retardo_cache() {
    return config ? config->retardo_cache : -1;
}

char* obtener_log_level() {
    return config ? config->log_level : NULL;
}