#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/socket.h>

#include "commons/log.h"

#include "utils/conexiones.h"
#include "utils/serializacion.h"
#include "utils/deserializacion.h"

#include "servidor.h"
#include "config.h"
#include "hilo-kernel.h"
#include "hilo-cpu.h"

#include "serializacion.h"

extern t_log* logger;

static int _iniciar_servidor_memoria();
static void* _esperar_clientes(void* arg);
static void* _handshake(void* arg);

void inicializar_servidor(){
    int fd_servidor_memoria = _iniciar_servidor_memoria();
    int* fd_servidor_memoria_ptr = malloc(sizeof(int));
    *fd_servidor_memoria_ptr = fd_servidor_memoria;
    
    pthread_t thread;
    pthread_create(&thread, NULL, _esperar_clientes, fd_servidor_memoria_ptr);
    pthread_join(thread, NULL);
}

static int _iniciar_servidor_memoria(){
    char* puerto_escucha = obtener_puerto_escucha();
    int fd_servidor_memoria = iniciar_servidor(puerto_escucha);

    if(fd_servidor_memoria == -1) {
        log_error(logger, "No se ha podido inicializar el servidor Memoria en el puerto %s.", puerto_escucha);
        exit(EXIT_FAILURE);
        return -1;
    }

    log_debug(logger, "Servidor Memoria Inicializado.");

    return fd_servidor_memoria;
}

static void* _esperar_clientes(void* arg){
    int fd_servidor_memoria = *((int*) arg);
    free(arg);
    
    while (true) {
        int fd_cliente = esperar_cliente(fd_servidor_memoria);        
        int* fd_cliente_ptr = malloc(sizeof(int));
        *fd_cliente_ptr = fd_cliente;
        
        pthread_t thread;
        pthread_create(&thread, NULL, _handshake, fd_cliente_ptr);
        pthread_detach(thread);
    }

    return NULL;
}

static void* _handshake(void* arg){ 
    int* fd_cliente_ptr = (int*)arg;
    
    t_header header = obtener_header(*fd_cliente_ptr);
    void* payload = obtener_payload(*fd_cliente_ptr);
    
    switch (header) {
        case HANDSHAKE_KERNEL: {
            t_paquete* respuesta = serializar_respuesta_handshake_kernel();
            enviar_paquete(respuesta, *fd_cliente_ptr);
            
            log_info(logger, "## Kernel Conectado - FD del socket: %i",  *fd_cliente_ptr);
            
            pthread_t thread;
            pthread_create(&thread, NULL, atender_kernel, fd_cliente_ptr);
            pthread_detach(thread);
            
            break;
        }

        case HANDSHAKE_CPU: { // mirar issues 4653 y 4610. (MMU)
            t_paquete* respuesta = serializar_respuesta_handshake_cpu(obtener_tam_pagina(), obtener_cantidad_niveles(), obtener_entradas_por_tabla());
            enviar_paquete(respuesta, *fd_cliente_ptr);
            
            log_debug(logger, "## CPU Conectado - FD del socket: %i", *fd_cliente_ptr);
            
            pthread_t thread;
            pthread_create(&thread, NULL, atender_cpu, fd_cliente_ptr);
            pthread_detach(thread);
            
            break;
        }

        default: {
            t_paquete* respuesta = serializar_respuesta_handshake_desconocido();
            enviar_paquete(respuesta, *fd_cliente_ptr);
            
            log_error(logger, "Valor no identificado en el Handshake");
            
            close(*fd_cliente_ptr);
            free(fd_cliente_ptr);
            
            break;
        }
    }

    destruir_payload(payload);

    return NULL;
}
