#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/socket.h>

#include "commons/log.h"

#include "utils/conexiones.h"
#include "utils/estructuras.h"
#include "utils/serializacion.h"
#include "utils/deserializacion.h"

#include "hilo-kernel.h"
#include "cpu.h"
#include "serializacion.h"
#include "deserializacion.h"
#include "config.h"


extern t_log* logger;
static int fd_dispatch;
static int fd_interrupt;

static int _conectar_con_dispatch();
static int _conectar_con_interrupt();
static void _handshake_con_kernel();
static void* _atender_dispatch();
static void* _atender_interrupt();


void inicializar_kernel(int id){
    fd_dispatch = _conectar_con_dispatch();
    fd_interrupt = _conectar_con_interrupt();
    _handshake_con_kernel(id);

    pthread_t thread_dispatch, thread_interrupt;
    pthread_create(&thread_dispatch, NULL, _atender_dispatch, NULL);
    pthread_detach(thread_dispatch);
    pthread_create(&thread_interrupt, NULL, _atender_interrupt, NULL);
    pthread_detach(thread_interrupt);
}

static int _conectar_con_dispatch(){
    char* ip_kernel = obtener_ip_kernel();
    char* puerto_kernel_dispatch = obtener_puerto_kernel_dispatch();
    
    int fd_dispatch = conectar_a_servidor(ip_kernel, puerto_kernel_dispatch);
    if (fd_dispatch < 0){
        exit(EXIT_FAILURE);
        log_error(logger, "Error al intentar conectar con Kernel Dispatch en %s:%s", ip_kernel, puerto_kernel_dispatch);
        return -1;
    }
    
    log_debug(logger, "Conexion establecida con Kernel Dispatch en %s:%s.", ip_kernel, puerto_kernel_dispatch);
    
    return fd_dispatch;
}

static int _conectar_con_interrupt(){
    char* ip_kernel = obtener_ip_kernel();
    char* puerto_kernel_interrupt = obtener_puerto_kernel_interrupt();
    
    int fd_dispatch = conectar_a_servidor(ip_kernel, puerto_kernel_interrupt);
    if (fd_dispatch < 0){
        exit(EXIT_FAILURE);
        log_error(logger, "Error al intentar conectar con Kernel Interrupt en %s:%s", ip_kernel, puerto_kernel_interrupt);
        return -1;
    }
    
    log_debug(logger, "Conexion establecida con Kernel Interrupt en %s:%s.", ip_kernel, puerto_kernel_interrupt);
    
    return fd_dispatch;
}

static void _handshake_con_kernel(int id){
    t_paquete* handshake_dispatch = serializar_handshake_kernel_dispatch(id);
    enviar_paquete(handshake_dispatch, fd_dispatch);

    t_paquete* handshake_interrupt = serializar_handshake_kernel_interrupt(id);
    enviar_paquete(handshake_interrupt, fd_interrupt);
    
    t_header header_dispatch = obtener_header(fd_dispatch);
    void* payload_dispatch = obtener_payload(fd_dispatch);

    t_header header_interrupt = obtener_header(fd_interrupt);
    void* payload_interrupt = obtener_payload(fd_interrupt);

    destruir_payload(payload_dispatch);
    destruir_payload(payload_interrupt);
    
    if (header_dispatch != HANDSHAKE_OK){
        log_error(logger, "Handshake fallido: Kernel Dispatch rechazó la conexión");
        close(fd_dispatch);
        close(fd_interrupt);
        exit(EXIT_FAILURE);
    }

    if (header_interrupt != HANDSHAKE_OK){
        log_error(logger, "Handshake fallido: Kernel Interrupt rechazó la conexión");
        close(fd_dispatch);
        close(fd_interrupt);
        exit(EXIT_FAILURE);
    }

    log_debug(logger, "Handshake con Kernel Establecido");
}

static void* _atender_dispatch(){
    t_header header;
    void* payload;
    
    int bytes_recibidos = recv(fd_dispatch, &header, sizeof(int), MSG_WAITALL);
    while(bytes_recibidos > 0){
        payload = obtener_payload(fd_dispatch);
        t_deserializado* deserializado = deserializar(header, payload);
        
        switch (header) {
            case INICIALIZAR_PROCESO: {
                int pid = deserializado->payload.inicializar_proceso.pid;
                int pc = deserializado->payload.inicializar_proceso.pc;
                log_debug(logger, "INICIALIZAR PROCESO %d %d", pid, pc);
                inicializar_nuevo_proceso(pid, pc);
                break;
            }
            
            case CONTINUAR_EXEC: {
                log_debug(logger, "CONTINUAR EXEC");
                continuar_exec();
                break;
            }

            default: {
                log_warning(logger, "Header desconocido en Dispatch: %d", header);
                break;
            }
            
        
        }

        destruir_payload(payload);
        destruir_deserializado(deserializado);
        bytes_recibidos = recv(fd_dispatch, &header, sizeof(int), MSG_WAITALL);
    }

    close(fd_dispatch);

    return NULL;
}  

static void* _atender_interrupt(){ 
    t_header header;
    void* payload;
    
    int bytes_recibidos = recv(fd_interrupt, &header, sizeof(int), MSG_WAITALL);
    while(bytes_recibidos > 0){
        payload = obtener_payload(fd_interrupt);
        t_deserializado* deserializado = deserializar(header, payload);
        
        log_info(logger, "## Llega interrupción al puerto Interrupt");
        setear_interrupcion();
        
        destruir_payload(payload);
        destruir_deserializado(deserializado);
        bytes_recibidos = recv(fd_interrupt, &header, sizeof(int), MSG_WAITALL);
    }
    
    close(fd_interrupt);

    return NULL;
}

void solicitar_syscall_io(int pid, int pc, char* dispositivo, int tiempo){
    t_paquete* paquete = serializar_syscall_io(pid, pc, dispositivo, tiempo);
    enviar_paquete(paquete, fd_dispatch);
}

void solicitar_syscall_init_proc(int pid, int pc, char* path, int tamanio){
    t_paquete* paquete = serializar_syscall_init_proc(pid, pc, path, tamanio);
    enviar_paquete(paquete, fd_dispatch);
}

void solicitar_syscall_dump_memory(int pid, int pc){
    t_paquete* paquete = serializar_syscall_dump_memory(pid, pc);
    enviar_paquete(paquete, fd_dispatch);
}

void solicitar_syscall_exit(int pid, int pc){
    t_paquete* paquete = serializar_syscall_exit(pid, pc);
    enviar_paquete(paquete, fd_dispatch);
}

void solicitar_desalojo(int pid, int pc){
    t_paquete* paquete = serializar_desalojo(pid, pc); 
    enviar_paquete(paquete, fd_dispatch);
}