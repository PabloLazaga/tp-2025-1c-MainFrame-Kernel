#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

#include "commons/log.h"

#include "memoria.h"
#include "config.h"
#include "paginacion.h"
#include "proceso.h"
#include "servidor.h"
#include "swap.h"

extern t_log* logger;
static int espacio_de_usuario_en_bytes;
static void* espacio_de_usuario_ptr;
static pthread_mutex_t mutex_espacio_usuario = PTHREAD_MUTEX_INITIALIZER;

void inicializar_memoria(){
    espacio_de_usuario_en_bytes = obtener_tam_memoria();
    espacio_de_usuario_ptr = calloc(1, espacio_de_usuario_en_bytes);
    inicializar_bit_map();
    inicializar_procesos();
    inicializar_swap();
    inicializar_servidor();
}

bool reservar_memoria(int tamanio){
    pthread_mutex_lock(&mutex_espacio_usuario);
    
    if (espacio_de_usuario_en_bytes < tamanio){
        pthread_mutex_unlock(&mutex_espacio_usuario);
        return false;
    }
    
    espacio_de_usuario_en_bytes -= tamanio;
    
    pthread_mutex_unlock(&mutex_espacio_usuario);

    return true;
}

void liberar_memoria(int tamanio){
    pthread_mutex_lock(&mutex_espacio_usuario);
    espacio_de_usuario_en_bytes += tamanio;
    pthread_mutex_unlock(&mutex_espacio_usuario);
}

void escribir_memoria(int direccion_fisica, char* datos){    
    char* direccion_real = (char*)espacio_de_usuario_ptr + direccion_fisica;
    
    retardo_memoria();
    
    pthread_mutex_lock(&mutex_espacio_usuario);
    memcpy(direccion_real, datos, strlen(datos));
    pthread_mutex_unlock(&mutex_espacio_usuario);
}

void escribir_memoria_binaria(int direccion_fisica, void* datos, int tamanio){
    char* direccion_real = (char*)espacio_de_usuario_ptr + direccion_fisica;

    pthread_mutex_lock(&mutex_espacio_usuario);
    memcpy(direccion_real, datos, tamanio);
    pthread_mutex_unlock(&mutex_espacio_usuario);
}

char* leer_string_memoria(int direccion_fisica, int tamanio){
    char* direccion_real = (char*)espacio_de_usuario_ptr + direccion_fisica;
    char* datos = malloc(tamanio+1);
    
    retardo_memoria();
    
    pthread_mutex_lock(&mutex_espacio_usuario);
    memcpy(datos, direccion_real, tamanio);
    pthread_mutex_unlock(&mutex_espacio_usuario);
    
    datos[tamanio] = '\0';
    return datos;
}

void* leer_memoria_binaria(int direccion_fisica, int tamanio){
    void* direccion_real = (char*)espacio_de_usuario_ptr + direccion_fisica;
    void* datos = malloc(tamanio);

    pthread_mutex_lock(&mutex_espacio_usuario);
    memcpy(datos, direccion_real, tamanio);
    pthread_mutex_unlock(&mutex_espacio_usuario);
    
    return datos;
}

void retardo_memoria(){
    int ms = obtener_retardo_memoria();
    usleep(ms * 1000);                   
}