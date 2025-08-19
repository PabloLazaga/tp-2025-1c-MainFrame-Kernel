#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <sys/socket.h>
#include <string.h>

#include "commons/log.h"

#include "utils/conexiones.h"
#include "utils/serializacion.h"
#include "utils/deserializacion.h"

#include "hilo-memoria.h"
#include "cpu.h"
#include "config.h"
#include "serializacion.h"
#include "deserializacion.h"


extern t_log* logger;
static int fd_memoria;
static int tam_pag;
static int entradas_por_tabla;
static int cantidad_niveles;

static t_deserializado* respuesta_solicitar_instruccion;
static int respuesta_acceso_tablas;
static char* respuesta_read;

static sem_t sem_esperar_respuesta;

static int _conectar_a_memoria();
static void _handshake_con_memoria();
static void* _atender_memoria(void* arg);

void inicializar_memoria(){
    fd_memoria = _conectar_a_memoria();
    sem_init(&sem_esperar_respuesta, 0, 0);
    _handshake_con_memoria();
    pthread_t thread;
    pthread_create(&thread, NULL, _atender_memoria, NULL);
    pthread_detach(thread);
}

static int _conectar_a_memoria() {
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

static void _handshake_con_memoria(){
    t_paquete* handshake = serializar_handshake_memoria();
    enviar_paquete(handshake, fd_memoria);

    t_header header = obtener_header(fd_memoria);
    void* payload = obtener_payload(fd_memoria);

    if (header != HANDSHAKE_OK){
        log_error(logger, "Handshake fallido: Memoria rechazó la conexión");
        destruir_payload(payload);
        close(fd_memoria);
        exit(EXIT_FAILURE);
    }

    int offset = 0;
    tam_pag = obtener_un_entero(payload, &offset);
    cantidad_niveles = obtener_un_entero(payload, &offset);
    entradas_por_tabla = obtener_un_entero(payload, &offset);
    

    destruir_payload(payload);
    
    log_debug(logger, "Handshake con Memoria establecido");
    log_debug(logger, "tam_pag: %d, cantidad_niveles: %d, entradas_por_tabla: %d,", tam_pag, entradas_por_tabla, cantidad_niveles);
}

static void* _atender_memoria(void* arg) { 
    t_header header;
    void* payload;
    
    int bytes_recibidos = recv(fd_memoria, &header, sizeof(int), MSG_WAITALL);
    while(bytes_recibidos > 0){
        payload = obtener_payload(fd_memoria);
        t_deserializado* deserializado = deserializar(header, payload);

        switch (header) {
            case RESPUESTA_SOLICITAR_INSTRUCCION: {
                respuesta_solicitar_instruccion = deserializado;
                sem_post(&sem_esperar_respuesta);
                break;
            }   
            case RESPUESTA_ACCESO_TABLAS: {
                respuesta_acceso_tablas = deserializado->payload.respuesta_acceso_tablas.marco;
                sem_post(&sem_esperar_respuesta);
                destruir_deserializado(deserializado);
                break;
            }
            case RESPUESTA_WRITE: {
                sem_post(&sem_esperar_respuesta);
                destruir_deserializado(deserializado);
                break;
            }
            case RESPUESTA_READ: {
                char* datos = deserializado->payload.respuesta_read.datos;
                respuesta_read = strdup(datos);
                sem_post(&sem_esperar_respuesta);
                destruir_deserializado(deserializado);
                break;
            }   
            default: {
                log_warning(logger, "Header desconocido en Memoria: %d", header);
                break;
            }
        }
        
        destruir_payload(payload);
        bytes_recibidos = recv(fd_memoria, &header, sizeof(int), MSG_WAITALL);
    }
    return NULL;
}

int obtener_tam_pag(){
    return tam_pag;
}

int obtener_entradas_por_tabla(){
    return entradas_por_tabla;
}

int obtener_cantidad_niveles(){
    return cantidad_niveles;
}

t_deserializado* solicitar_instruccion(int pid, int pc){
    t_paquete* paquete = serializar_solicitar_instruccion(pid, pc);
    enviar_paquete(paquete, fd_memoria);
    sem_wait(&sem_esperar_respuesta);    
    return respuesta_solicitar_instruccion;
}

int solicitar_acceso_tablas(int pid, int pagina, int* entradas){
    t_paquete* paquete = serializar_acceso_tablas(pid, entradas, cantidad_niveles);
    enviar_paquete(paquete, fd_memoria);
    sem_wait(&sem_esperar_respuesta);
    log_info(logger, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", pid, pagina, respuesta_acceso_tablas);
    return respuesta_acceso_tablas;
}

void solicitar_write(int pid, int direccion_fisica, char* datos){
    t_paquete* paquete = serializar_write(pid, direccion_fisica, datos);
    enviar_paquete(paquete, fd_memoria);
    sem_wait(&sem_esperar_respuesta);
    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", pid, direccion_fisica, datos);
}

char* solicitar_read(int pid, int direccion_fisica, int tamanio){
    t_paquete* paquete = serializar_read(pid, direccion_fisica, tamanio);
    enviar_paquete(paquete, fd_memoria);
    sem_wait(&sem_esperar_respuesta);
    log_info(logger, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %s", pid, direccion_fisica, respuesta_read);
    return respuesta_read;
}
