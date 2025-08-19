#include <unistd.h>
#include <stdlib.h>

#include "commons/log.h"

#include "utils/estructuras.h"
#include "utils/conexiones.h"
#include "utils/deserializacion.h"

#include "hilo-memoria.h"
#include "serializacion.h"
#include "config.h"


extern t_log* logger;

static int _conectar_con_memoria();
static void _handshake_memoria(int fd_memoria);

t_header enviar_inicializar_proceso_a_memoria(int pid, char* path, int tamanio){
    int fd_memoria = _conectar_con_memoria();
    _handshake_memoria(fd_memoria);


    t_paquete* paquete = serializar_inicializar_proceso(pid, path, tamanio);
    enviar_paquete(paquete, fd_memoria);

    t_header header = obtener_header(fd_memoria);

    close(fd_memoria);
    
    return header;
}

t_header enviar_finalizar_proceso_a_memoria(int pid){
    int fd_memoria = _conectar_con_memoria();
    _handshake_memoria(fd_memoria);


    t_paquete* paquete = serializar_finalizar_proceso(pid);
    enviar_paquete(paquete, fd_memoria);

    t_header header = obtener_header(fd_memoria);

    close(fd_memoria);
    
    return header;
}

t_header enviar_suspender_proceso_a_memoria(int pid){
    int fd_memoria = _conectar_con_memoria();
    _handshake_memoria(fd_memoria);

    t_paquete* paquete = serializar_suspender_proceso(pid);
    enviar_paquete(paquete, fd_memoria);
    
    t_header header = obtener_header(fd_memoria);

    close(fd_memoria);
    
    return header;
}

t_header enviar_reanudar_proceso_a_memoria(int pid){
    int fd_memoria = _conectar_con_memoria();
    _handshake_memoria(fd_memoria);

    t_paquete* paquete = serializar_reanudar_proceso(pid);
    enviar_paquete(paquete, fd_memoria);
    
    t_header header = obtener_header(fd_memoria);

    close(fd_memoria);
    
    return header;
}

t_header enviar_memory_dump(int pid){
    int fd_memoria = _conectar_con_memoria();
    _handshake_memoria(fd_memoria);

    t_paquete* paquete = serializar_memory_dump(pid);
    enviar_paquete(paquete, fd_memoria);
    
    t_header header = obtener_header(fd_memoria);

    close(fd_memoria);
    
    return header;
}

static int _conectar_con_memoria() {
    char* ip_memoria = obtener_ip_memoria();
    char* puerto_memoria = obtener_puerto_memoria();
    int fd_memoria = conectar_a_servidor(ip_memoria, puerto_memoria);

    if (fd_memoria < 0) {
        log_error(logger, "Error al intentar conectar con Memoria en %s:%s", ip_memoria, puerto_memoria);
        exit(EXIT_FAILURE);
        return -1;
    }

    log_debug(logger, "Conexion establecida con Memoria en %s:%s", ip_memoria, puerto_memoria);
    
    return fd_memoria;
}

static void _handshake_memoria(int fd_memoria){
    t_paquete* handshake = serializar_handshake_memoria();
    enviar_paquete(handshake, fd_memoria);
    
    t_header header = obtener_header(fd_memoria);
    void* payload = obtener_payload(fd_memoria);
    
    destruir_payload(payload);
    
    if (header != HANDSHAKE_OK){
        log_error(logger, "Handshake fallido: Memoria rechazó la conexión");
        close(fd_memoria);
        exit(EXIT_FAILURE);
    }

    log_debug(logger, "Handshake con Memoria establecido");
}