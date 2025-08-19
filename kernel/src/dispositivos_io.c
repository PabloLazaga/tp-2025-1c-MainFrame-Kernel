#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>

#include <commons/log.h>
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>

#include "utils/serializacion.h"

#include "dispositivos_io.h"
#include "serializacion.h"
#include "proceso.h"
#include "hilo-io.h"
#include "hilo-memoria.h"
#include "config.h"
#include "planificadores.h"

typedef struct {
    bool* timer_valido;
    int pid;
    char* dispositivo;
} t_args_timer;

typedef struct {
    bool* timer_valido;
    t_proceso* proceso;         // Proceso
    int tiempo;                // Tiempo que debe ejecutar en I/O
    bool cambio_estado;
    bool entrada_libre;
} t_entrada_io;

typedef struct {
    int ref_count;              // Cuenta la cantidad de dispositivos que tiene esta cola
    t_list* list_blocked;       // Lista de Entradas
} t_cola_dispositivo;  

extern t_log* logger;
static t_list* list_dispositivos;
static pthread_mutex_t mutex_list_dispositivos = PTHREAD_MUTEX_INITIALIZER;
static t_dictionary* bloqueados_por_dispositivos;
static pthread_mutex_t mutex_bloqueados_por_dispositivos = PTHREAD_MUTEX_INITIALIZER;

static void _crear_entrada(t_dispositivo* dispositivo);
static t_dispositivo* _obtener_dispositivo(char* nombre);
void* _timer(void* args);
static t_entrada_io* _buscar_entrada(int pid, char* dispositivo);
static t_entrada_io* _buscar_entrada_libre(char* dispositivo);
static t_entrada_io* _remover_entrada(int pid, char* dispositivo);

// TERMINAR DESCONEXION Y DESTRUIR DISPOSITIVO && COLA AL CONECTAR UN DISPOSITIVO 

// 1. mutex_bloqueados_por_dispositivos 
// 2. mutex_list_dispositivos
// 3. mutex_dispositivo

void inicializar_dispositivos(){
    bloqueados_por_dispositivos = dictionary_create();
    list_dispositivos = list_create();
}

t_dispositivo* crear_dispositivo(int fd, char* nombre){
    t_dispositivo* dispositivo = malloc(sizeof(*dispositivo));

    dispositivo->nombre = strdup(nombre);
    dispositivo->fd = fd;
    dispositivo->pid = -1;
    pthread_mutex_init(&dispositivo->mutex, NULL);

    pthread_mutex_lock(&mutex_bloqueados_por_dispositivos);
    pthread_mutex_lock(&mutex_list_dispositivos);
    
    list_add(list_dispositivos, dispositivo);
    _crear_entrada(dispositivo);
    
    pthread_mutex_unlock(&mutex_list_dispositivos);
    pthread_mutex_unlock(&mutex_bloqueados_por_dispositivos);
    
    
    log_debug(logger, "IO %s conectado", dispositivo->nombre);

    return dispositivo;
}

static void _crear_entrada(t_dispositivo* dispositivo){
    t_cola_dispositivo* cola_dispositivo = dictionary_get(bloqueados_por_dispositivos, dispositivo->nombre);
    if (cola_dispositivo){
        t_entrada_io* entrada_libre = _buscar_entrada_libre(dispositivo->nombre);
        if (entrada_libre) {
            int pid = obtener_pid(entrada_libre->proceso);
            int tiempo = entrada_libre->tiempo;
            int fd = dispositivo->fd;
            
            dispositivo->pid = pid;
            
            enviar_io(pid, tiempo, fd, dispositivo->nombre);
        }
        
        cola_dispositivo->ref_count++;
        return;
    }

    cola_dispositivo = malloc(sizeof(t_cola_dispositivo));
    cola_dispositivo->list_blocked = list_create();
    cola_dispositivo->ref_count = 1;
    dictionary_put(bloqueados_por_dispositivos, dispositivo->nombre, cola_dispositivo);
}

void asignar_dispositivo(char* nombre, int tiempo, t_proceso* proceso){
    cambiar_estado(proceso, BLOCKED);
    
    pthread_mutex_lock(&mutex_bloqueados_por_dispositivos);
    pthread_mutex_lock(&mutex_list_dispositivos);

    t_cola_dispositivo* cola_dispositivo = dictionary_get(bloqueados_por_dispositivos, nombre);
    t_dispositivo* dispositivo = _obtener_dispositivo(nombre);
    
    if (!dispositivo && !cola_dispositivo){
        finalizar_proceso(proceso);
        pthread_mutex_unlock(&mutex_list_dispositivos);
        pthread_mutex_unlock(&mutex_bloqueados_por_dispositivos);
        return;
    }

    t_args_timer* args_timer = malloc(sizeof(t_args_timer));
    args_timer->pid = obtener_pid(proceso);
    args_timer->dispositivo = strdup(nombre);
    args_timer->timer_valido = malloc(sizeof(bool));
    *args_timer->timer_valido = true;

    pthread_t thread_timer;
    pthread_create(&thread_timer, NULL, _timer, args_timer);
    pthread_detach(thread_timer);
    
    t_entrada_io* entrada_io = malloc(sizeof(t_entrada_io));
    entrada_io->proceso = proceso;
    entrada_io->tiempo = tiempo;
    entrada_io->timer_valido = args_timer->timer_valido;
    entrada_io->cambio_estado = false;
    entrada_io->entrada_libre = true;
    
    list_add(cola_dispositivo->list_blocked, entrada_io);
    
    if (dispositivo){
        int pid = obtener_pid(proceso);
        int fd = dispositivo->fd;
        dispositivo->pid = pid;
        
        entrada_io->entrada_libre = false;
        
        enviar_io(pid, tiempo, fd, dispositivo->nombre);
        
        pthread_mutex_unlock(&dispositivo->mutex);
    } 
    
    pthread_mutex_unlock(&mutex_list_dispositivos);
    pthread_mutex_unlock(&mutex_bloqueados_por_dispositivos);
}

void finaliza_io(t_dispositivo* dispositivo){
    pthread_mutex_lock(&mutex_bloqueados_por_dispositivos);
    pthread_mutex_lock(&mutex_list_dispositivos);
    pthread_mutex_lock(&dispositivo->mutex);
    
    t_entrada_io* entrada_io = _remover_entrada(dispositivo->pid, dispositivo->nombre);
    
    if (entrada_io->cambio_estado) {
        log_info(logger, "## (%d) finalizó IO y pasa a SUSP_READY", obtener_pid(entrada_io->proceso));
        agregar_proceso_a_susp_ready(entrada_io->proceso);
    } else {
        log_info(logger, "## (%d) finalizó IO y pasa a READY", obtener_pid(entrada_io->proceso));
        agregar_proceso_a_ready(entrada_io->proceso);
        *entrada_io->timer_valido = false;
    }
    
    free(entrada_io);
    
    dispositivo->pid = -1;
    
    t_entrada_io* entrada_libre = _buscar_entrada_libre(dispositivo->nombre);
    if (entrada_libre){
        int pid = obtener_pid(entrada_libre->proceso);
        int tiempo = entrada_libre->tiempo;
        int fd = dispositivo->fd;
        
        dispositivo->pid = pid;
        
        enviar_io(pid, tiempo, fd, dispositivo->nombre);
    }
    
    pthread_mutex_unlock(&dispositivo->mutex); 
    pthread_mutex_unlock(&mutex_list_dispositivos);
    pthread_mutex_unlock(&mutex_bloqueados_por_dispositivos);   
}

void desconexion_dispositivo(t_dispositivo* dispositivo){
    pthread_mutex_lock(&mutex_bloqueados_por_dispositivos);
    pthread_mutex_lock(&mutex_list_dispositivos);
    pthread_mutex_lock(&dispositivo->mutex);

    if (dispositivo->pid != -1){
        t_entrada_io* entrada_io = _remover_entrada(dispositivo->pid, dispositivo->nombre);
        finalizar_proceso(entrada_io->proceso);
        free(entrada_io);
    }

    t_cola_dispositivo* cola_dispositivo = dictionary_get(bloqueados_por_dispositivos, dispositivo->nombre);
    cola_dispositivo->ref_count--;
    
    if(cola_dispositivo->ref_count == 0){
        while (!list_is_empty(cola_dispositivo->list_blocked)) {
            t_entrada_io* entrada_io = list_remove(cola_dispositivo->list_blocked, 0);
            finalizar_proceso(entrada_io->proceso);
            free(entrada_io);
        }
    
        list_destroy(cola_dispositivo->list_blocked);
        dictionary_remove(bloqueados_por_dispositivos, dispositivo->nombre);
        free(cola_dispositivo);
    }


    list_remove_element(list_dispositivos, dispositivo);
    
    log_debug(logger, "IO %s desconectado", dispositivo->nombre);

    pthread_mutex_unlock(&dispositivo->mutex);
    pthread_mutex_unlock(&mutex_list_dispositivos);
    pthread_mutex_unlock(&mutex_bloqueados_por_dispositivos);

    pthread_mutex_destroy(&dispositivo->mutex);
    free(dispositivo->nombre);
    free(dispositivo);
}

void* _timer(void* args){
    t_args_timer* args_timer = (t_args_timer*) args;

    int ms = obtener_tiempo_suspension();
    usleep(ms*1000);

    int pid = args_timer->pid;
    char* dispositvo = args_timer->dispositivo;

    pthread_mutex_lock(&mutex_bloqueados_por_dispositivos);
    //pthread_mutex_lock(&mutex_list_dispositivos);
    //pthread_mutex_lock(&dispositivo->mutex);

    t_entrada_io* entrada_io = _buscar_entrada(pid, dispositvo);
    if (entrada_io && *args_timer->timer_valido){ 
        entrada_io->cambio_estado = true;
        enviar_suspender_proceso_a_memoria(pid);
        cambiar_estado(entrada_io->proceso, SUSP_BLOCKED);
        notificar_liberacion_memoria();
    }
    
    free(args_timer->dispositivo);
    free(args_timer->timer_valido);
    args_timer->timer_valido = NULL;
    free(args_timer);
    args_timer = NULL;
    
    //pthread_mutex_unlock(&dispositivo->mutex);
    //pthread_mutex_unlock(&mutex_list_dispositivos);
    pthread_mutex_unlock(&mutex_bloqueados_por_dispositivos);

    return NULL;
}

static t_dispositivo* _obtener_dispositivo(char* nombre){
    for (int i = 0; i < list_size(list_dispositivos); i++) {
        t_dispositivo* dispositivo = list_get(list_dispositivos, i); 
        pthread_mutex_lock(&dispositivo->mutex);
        if (!strcmp(dispositivo->nombre, nombre) && dispositivo->pid == -1) {
            return dispositivo;
        }
        pthread_mutex_unlock(&dispositivo->mutex);
    }
    
    return NULL;
}

static t_entrada_io* _buscar_entrada(int pid, char* dispositivo){
    t_cola_dispositivo* cola_dispositivo = dictionary_get(bloqueados_por_dispositivos, dispositivo);

    if (!cola_dispositivo){
        return NULL;
    }

    for (int i = 0; i < list_size(cola_dispositivo->list_blocked); i++){
        t_entrada_io* entrada_io = list_get(cola_dispositivo->list_blocked, i);
        if (obtener_pid(entrada_io->proceso) == pid){
            return entrada_io;
        }
    }
    
    return NULL;
}

static t_entrada_io* _buscar_entrada_libre(char* dispositivo){
    t_cola_dispositivo* cola_dispositivo = dictionary_get(bloqueados_por_dispositivos, dispositivo);

    if (!cola_dispositivo){
        return NULL;
    }

    for (int i = 0; i < list_size(cola_dispositivo->list_blocked); i++){
        t_entrada_io* entrada_io = list_get(cola_dispositivo->list_blocked, i);
        if (entrada_io->entrada_libre){
            entrada_io->entrada_libre = false;
            return entrada_io;
        }
    }
    
    return NULL;
}

static t_entrada_io* _remover_entrada(int pid, char* dispositivo){
    t_cola_dispositivo* cola_dispositivo = dictionary_get(bloqueados_por_dispositivos, dispositivo);

    if (!cola_dispositivo) {
        return NULL;
    }

    for (int i = 0; i < list_size(cola_dispositivo->list_blocked); i++) {
        t_entrada_io* entrada_io = list_get(cola_dispositivo->list_blocked, i);  
        if (obtener_pid(entrada_io->proceso) == pid) {
            list_remove(cola_dispositivo->list_blocked, i);
            return entrada_io;
        }
    }

    return NULL;
}