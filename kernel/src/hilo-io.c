#include <stdlib.h>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>

#include <commons/log.h>

#include "utils/estructuras.h"
#include "utils/conexiones.h"
#include "utils/deserializacion.h"

#include "hilo-io.h"
#include "dispositivos_io.h"
#include "config.h"
#include "serializacion.h"
#include "deserializacion.h"

extern t_log* logger;
static int fd_servidor_io;

static int _iniciar_servidor_io();
static void* _esperar_ios(void* arg);
static void* _handshake_io(void* arg);
static void* _atender_io(void* arg);

void inicializar_io(){
    fd_servidor_io = _iniciar_servidor_io();
    inicializar_dispositivos();
    pthread_t thread_ios;
    pthread_create(&thread_ios, NULL, _esperar_ios, NULL);
    pthread_detach(thread_ios);
}

static int _iniciar_servidor_io(){
    char* puerto_escucha_io = obtener_puerto_escucha_io();
    int fd_servidor_io = iniciar_servidor(puerto_escucha_io);  
    if(fd_servidor_io == -1) {
        log_error(logger, "No se ha podido inicializar el servidor IO en el puerto: %s", puerto_escucha_io);
        exit(EXIT_FAILURE);
        return -1;
    }
    
    log_debug(logger, "Servidor IO Inicializado en el puerto: %s.", puerto_escucha_io);
    
    return fd_servidor_io;
}

static void* _esperar_ios(void* arg){    
    while(true) {
        int fd_io = esperar_cliente(fd_servidor_io);
        
        int* fd_io_ptr = malloc(sizeof(*fd_io_ptr));
        *fd_io_ptr = fd_io;
        
        pthread_t thread_handshake;
        pthread_create(&thread_handshake, NULL, _handshake_io, fd_io_ptr);
        pthread_detach(thread_handshake);
    }

    return NULL;
}

static void* _handshake_io(void* arg){
    int fd = *(int*) arg;
    free(arg);

    t_header header = obtener_header(fd);
    void* payload = obtener_payload(fd);
    t_deserializado* deserializado = deserializar(header, payload);
    
    switch (header) {
        case HANDSHAKE_IO: {
            t_paquete* respuesta = serializar_respuesta_handshake_io();
            enviar_paquete(respuesta, fd);
            
            t_dispositivo* dispositivo = crear_dispositivo(fd, deserializado->payload.handshake_io.nombre);
            
            pthread_t thread_ios;
            pthread_create(&thread_ios, NULL, _atender_io, dispositivo);
            pthread_detach(thread_ios);
            break;
        }
        default: {
            t_paquete* respuesta = serializar_respuesta_handshake_error();
            enviar_paquete(respuesta, fd);
            log_error(logger, "Valor no identificado en el Handshake");
            close(fd);
            break;
        }
    }
    
    destruir_deserializado(deserializado);
    destruir_payload(payload);

    return NULL;
}

static void* _atender_io(void* arg){
    t_dispositivo* dispositivo = (t_dispositivo*)arg;
    
    t_header header;
    void* payload;
    
    int bytes_recibidos = recv(dispositivo->fd, &header, sizeof(int), MSG_WAITALL);
    while (bytes_recibidos > 0) {
        payload = obtener_payload(dispositivo->fd);
        t_deserializado* deserializado = deserializar(header, payload);
        
        switch (header) {
            case FINALIZACION_IO: {
                finaliza_io(dispositivo);
                break;
            }
            default: {
                log_error(logger, "Header desconocido recibido en IO: %d", header);
                break;
            }      
        }
        
        destruir_payload(payload);
        destruir_deserializado(deserializado);
        bytes_recibidos = recv(dispositivo->fd, &header, sizeof(int), MSG_WAITALL);
    }
    
    int fd = dispositivo->fd;            
    desconexion_dispositivo(dispositivo);
    close(fd);  
    
    return NULL;
}

void enviar_io(int pid, int tiempo, int fd, char* nombre){
    t_paquete* paquete = serializar_inicializacion_io(pid, tiempo);
    enviar_paquete(paquete, fd);
    log_info(logger, "## (%d) - Bloqueado por IO: %s", pid, nombre);
}