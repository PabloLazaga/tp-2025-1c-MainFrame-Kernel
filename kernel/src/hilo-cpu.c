#include <pthread.h>
#include <sys/socket.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <commons/collections/list.h>
#include <commons/config.h>
#include <commons/temporal.h>
#include <commons/log.h>

#include "utils/estructuras.h"
#include "utils/conexiones.h"
#include "utils/serializacion.h"
#include "utils/deserializacion.h"

#include "hilo-cpu.h"
#include "hilo-io.h"
#include "dispositivos_io.h"
#include "hilo-memoria.h"
#include "planificadores.h"
#include "deserializacion.h"
#include "serializacion.h"
#include "config.h"

typedef struct {
    int id;
    int fd_dispatch;
    int fd_interrupt;
    t_proceso* proceso_en_ejecucion;
    t_temporal* temporizador;
    pthread_mutex_t mutex;
} t_cpu;

extern t_log* logger;
static int fd_server_dispatch;
static int fd_server_interrupt;
static t_list* lista_cpus;
static pthread_mutex_t mutex_lista_cpus = PTHREAD_MUTEX_INITIALIZER;

static int _iniciar_servidor_dispatch();
static int _iniciar_servidor_interrupt();
static void* _esperar_cpus(void* arg);
static void* _handshake_cpu(void* arg);
static void* _atender_procesos(void* arg);
static void* _atender_interrupciones(void* arg);


static void _extraer_proceso_y_rafaga(t_cpu* cpu, t_proceso** proceso, int64_t* rafaga);
static bool _existe_cpu_libre();
static t_cpu* _obtener_cpu_libre();
static t_cpu* _obtener_cpu_a_desalojar(double estimado_del_nuevo_proceso);

void inicializar_cpu(){
    fd_server_dispatch = _iniciar_servidor_dispatch();
    fd_server_interrupt = _iniciar_servidor_interrupt();
    
    lista_cpus = list_create();
    
    pthread_t thread_cpus;
    pthread_create(&thread_cpus, NULL, _esperar_cpus, NULL);
    pthread_detach(thread_cpus);
}

static int _iniciar_servidor_dispatch(){
    char* puerto_escucha_dispatch = obtener_puerto_escucha_dispatch();
    int fd_servidor_dispatch = iniciar_servidor(puerto_escucha_dispatch);  
    if(fd_servidor_dispatch == -1) {
        log_error(logger, "No se ha podido inicializar el servidor Dispatch en el puerto: %s", puerto_escucha_dispatch);
        exit(EXIT_FAILURE);
        return -1;
    }

    log_debug(logger, "Servidor Dispatch Inicializado en el puerto: %s.", puerto_escucha_dispatch);
    
    return fd_servidor_dispatch;
} 

static int _iniciar_servidor_interrupt(){
    char* puerto_escucha_interrupt = obtener_puerto_escucha_interrupt();
    int fd_servidor_interrupt = iniciar_servidor(puerto_escucha_interrupt);  
    if(fd_servidor_interrupt == -1) {
        log_error(logger, "No se ha podido inicializar el servidor Interrupt en el puerto: %s", puerto_escucha_interrupt);
        exit(EXIT_FAILURE);
        return -1;
    }
    
    log_debug(logger, "Servidor Interrupt Inicializado en el puerto: %s", puerto_escucha_interrupt);
    
    return fd_servidor_interrupt;
}

static void* _esperar_cpus(void* arg){
    while (true) {
        int fd_dispatch = esperar_cliente(fd_server_dispatch); 
        int fd_interrupt = esperar_cliente(fd_server_interrupt);
        
        if (fd_dispatch == -1){
            log_error(logger, "Error en el intento de conexion de Dispatch");
            continue;
        }
        
        if (fd_interrupt == -1){
            log_error(logger, "Error en el intento de conexion de Interrupt");
            continue;
        }

        t_cpu* cpu = malloc(sizeof(*cpu));
        cpu->fd_dispatch = fd_dispatch;
        cpu->fd_interrupt = fd_interrupt;
        cpu->proceso_en_ejecucion = NULL;
        cpu->temporizador = NULL;
        pthread_mutex_init(&cpu->mutex, NULL);
        
        pthread_t thread_handshake;
        pthread_create(&thread_handshake, NULL, _handshake_cpu, cpu);
        pthread_detach(thread_handshake);
    }

    return NULL;
}

static void* _handshake_cpu(void* arg){
    t_cpu* cpu = (t_cpu*) arg;

    t_header header_dispatch = obtener_header(cpu->fd_dispatch);
    void* payload_dispatch = obtener_payload(cpu->fd_dispatch);
    t_deserializado* deserializado_dispatch = deserializar(header_dispatch, payload_dispatch);
    
    if (header_dispatch != HANDSHAKE_CPU_DISPATCH) {
        t_paquete* respuesta = serializar_respuesta_handshake_error();
        enviar_paquete(respuesta, cpu->fd_dispatch);
        
        destruir_deserializado(deserializado_dispatch);
        destruir_payload(payload_dispatch);
        close(cpu->fd_dispatch);
        
        pthread_mutex_destroy(&cpu->mutex);
        free(cpu);
        return NULL;
    }

    
    t_paquete* respuesta_dispatch = serializar_respuesta_handshake_cpu_dispatch();
    enviar_paquete(respuesta_dispatch, cpu->fd_dispatch);
    
    t_header header_interrupt = obtener_header(cpu->fd_interrupt);
    void* payload_interrupt = obtener_payload(cpu->fd_interrupt);
    t_deserializado* deserializado_interrupt = deserializar(header_interrupt, payload_interrupt);
    
    if (header_interrupt != HANDSHAKE_CPU_INTERRUPT) {
        t_paquete* respuesta = serializar_respuesta_handshake_error();
        enviar_paquete(respuesta, cpu->fd_interrupt);
        
        destruir_deserializado(deserializado_dispatch);
        destruir_payload(payload_dispatch);
        close(cpu->fd_dispatch);
        
        destruir_deserializado(deserializado_interrupt);
        destruir_payload(payload_interrupt);
        close(cpu->fd_interrupt);

        pthread_mutex_destroy(&cpu->mutex);
        free(cpu);
        return NULL;
    }

    t_paquete* respuesta_interrupt = serializar_respuesta_handshake_cpu_interrupt();
    enviar_paquete(respuesta_interrupt, cpu->fd_interrupt);
    
    
    cpu->id = deserializado_dispatch->payload.handshake_cpu_dispatch.id;
    
    pthread_mutex_lock(&mutex_lista_cpus);
    list_add(lista_cpus, cpu);
    pthread_mutex_unlock(&mutex_lista_cpus);
    
    pthread_t thread_procesos; 
    pthread_create(&thread_procesos, NULL, _atender_procesos, cpu);
    pthread_detach(thread_procesos);

    pthread_t thread_interrupciones;
    pthread_create(&thread_interrupciones, NULL, _atender_interrupciones, cpu);
    pthread_detach(thread_interrupciones);

    log_debug(logger, "CPU (%d) ON, Dispatch: %d, Interrupt: %d", cpu->id, cpu->fd_dispatch, cpu->fd_interrupt);
    incrementar_multiprocesamiento();

    destruir_deserializado(deserializado_dispatch);
    destruir_payload(payload_dispatch);

    destruir_deserializado(deserializado_interrupt);
    destruir_payload(payload_interrupt);

    return NULL;
}

static void* _atender_procesos(void* arg){
    t_cpu* cpu = (t_cpu*)arg; 
    
    t_header header;
    void* payload;
    
    int bytes_recibidos = recv(cpu->fd_dispatch, &header, sizeof(int), MSG_WAITALL);
    
    while(bytes_recibidos > 0){
        payload = obtener_payload(cpu->fd_dispatch);
        t_deserializado* deserializado = deserializar(header, payload);
        
        switch (header){
            case SYSCALL_IO: {
                int pid = deserializado->payload.syscall_io.pid;
                int pc = deserializado->payload.syscall_io.pc;
                char* nombre = deserializado->payload.syscall_io.nombre;
                int tiempo = deserializado->payload.syscall_io.tiempo;

                log_info(logger, "## (%d) - Solicitó syscall: IO", pid);  
                
                t_proceso* proceso;
                int64_t rafaga;
                _extraer_proceso_y_rafaga(cpu, &proceso, &rafaga);
                
                actualizar_pc(proceso, pc);
                actualizar_estimacion(proceso, rafaga);
                asignar_dispositivo(nombre, tiempo, proceso);

                incrementar_multiprocesamiento();
                break;
            }      
            case SYSCALL_INIT_PROC: {
                int pid = deserializado->payload.syscall_init_proc.pid;
                int pc = deserializado->payload.syscall_init_proc.pc;
                char* path = deserializado->payload.syscall_init_proc.path;
                int tamanio = deserializado->payload.syscall_init_proc.tamanio;
                
                log_info(logger, "## (%d) - Solicitó syscall: INIT_PROC", pid);
                
                crear_proceso(path, tamanio);
                
                pthread_mutex_lock(&cpu->mutex);
                enviar_paquete(serializar_continuar_exec(), cpu->fd_dispatch);
                pthread_mutex_unlock(&cpu->mutex);
                break;
            }
            case SYSCALL_DUMP_MEMORY: {
                int pid = deserializado->payload.syscall_dump_memory.pid;
                int pc = deserializado->payload.syscall_dump_memory.pc;
                
                t_proceso* proceso;
                int64_t rafaga;
                _extraer_proceso_y_rafaga(cpu, &proceso, &rafaga);
                
                log_info(logger, "## (%d) - Solicitó syscall: DUMP_MEMORY", pid);
                
                actualizar_pc(proceso, pc);
                actualizar_estimacion(proceso, rafaga);
                cambiar_estado(proceso, BLOCKED);
                enviar_memory_dump(obtener_pid(proceso));
                
                agregar_proceso_a_ready(proceso);

                incrementar_multiprocesamiento();
                break;
            }
            case SYSCALL_EXIT: {                
                int pid = deserializado->payload.syscall_exit.pid;
                int pc = deserializado->payload.syscall_exit.pc;
                
                t_proceso* proceso;
                int64_t rafaga;
                _extraer_proceso_y_rafaga(cpu, &proceso, &rafaga);

                log_info(logger, "## (%d) - Solicitó syscall: EXIT", pid);
                
                finalizar_proceso(proceso);

                incrementar_multiprocesamiento();
                break;
            }
            case DESALOJO: {
                int pid = deserializado->payload.desalojo.pid;
                int pc = deserializado->payload.desalojo.pc;
                
                t_proceso* proceso;
                int64_t rafaga;
                _extraer_proceso_y_rafaga(cpu, &proceso, &rafaga);
                
                log_info(logger, "## (%d) - Desalojado por algoritmo SJF/SRT", pid);
                
                actualizar_pc(proceso, pc);
                actualizar_estimado(proceso, rafaga);
                
                agregar_proceso_a_ready(proceso);
                incrementar_multiprocesamiento();
                break;
            }
            default: {
                log_error(logger, "Header desconocido recibido en CPU: %d", header);
                break;
            }
        }
        
        destruir_payload(payload);
        destruir_deserializado(deserializado);
        bytes_recibidos = recv(cpu->fd_dispatch, &header, sizeof(int), MSG_WAITALL);
    }
    
    close(cpu->fd_dispatch);
    return NULL;
}

static void _extraer_proceso_y_rafaga(t_cpu* cpu, t_proceso** proceso, int64_t* rafaga){
    pthread_mutex_lock(&cpu->mutex);
    *proceso = cpu->proceso_en_ejecucion;
    cpu->proceso_en_ejecucion = NULL;
    t_temporal* temporizador = cpu->temporizador;
    cpu->temporizador = NULL;
    pthread_mutex_unlock(&cpu->mutex);

    *rafaga = temporal_gettime(temporizador);
    temporal_destroy(temporizador);
}

static void* _atender_interrupciones(void* arg){
    return NULL;
}

void asignar_cpu(t_proceso* proceso) {
    t_cpu* cpu = _obtener_cpu_libre();

    if (!cpu) {
        log_error(logger, "## (%d) CPU NO DISPONIBLE????????? wtf?", obtener_pid(proceso));
        return;
    }
    
    t_paquete* paquete_init_exec = serializar_inicializar_proceso_en_cpu(obtener_pid(proceso), obtener_pc(proceso));
    enviar_paquete(paquete_init_exec, cpu->fd_dispatch);
    
    log_debug(logger, "## (%d) Enviado a CPU %d con PC = %d", obtener_pid(proceso), cpu->id, obtener_pc(proceso));

    cpu->proceso_en_ejecucion = proceso;
    cpu->temporizador = temporal_create();
    
    pthread_mutex_unlock(&cpu->mutex);
}

static t_cpu* _obtener_cpu_libre(){
    pthread_mutex_lock(&mutex_lista_cpus);
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        pthread_mutex_lock(&cpu->mutex);
        if (!cpu->proceso_en_ejecucion) {
            pthread_mutex_unlock(&mutex_lista_cpus);
            return cpu;
        }
        pthread_mutex_unlock(&cpu->mutex);
    }
    pthread_mutex_unlock(&mutex_lista_cpus);
    return NULL;
}

void desalojo(double estimado_del_nuevo_proceso){
    if (_existe_cpu_libre()){
        return;
    }

    t_cpu* cpu_a_desalojar = _obtener_cpu_a_desalojar(estimado_del_nuevo_proceso);
    if (!cpu_a_desalojar){
        return;
    }
    
    t_paquete* paquete = serializar_desalojo();
    enviar_paquete(paquete, cpu_a_desalojar->fd_interrupt);
}

static bool _existe_cpu_libre(){
    pthread_mutex_lock(&mutex_lista_cpus);
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        pthread_mutex_lock(&cpu->mutex);
        if (!cpu->proceso_en_ejecucion) {
            pthread_mutex_unlock(&cpu->mutex);
            pthread_mutex_unlock(&mutex_lista_cpus);
            return true;
        }
        pthread_mutex_unlock(&cpu->mutex);
    }
    pthread_mutex_unlock(&mutex_lista_cpus);
    return false;
}

static t_cpu* _obtener_cpu_a_desalojar(double estimado_del_nuevo_proceso){
    double rafaga_restante_maxima;
    t_cpu* cpu_a_desalojar = NULL;
    
    pthread_mutex_lock(&mutex_lista_cpus);
    
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        pthread_mutex_lock(&cpu->mutex);
        double estimado = obtener_estimado(cpu->proceso_en_ejecucion);
        int64_t rafaga_ejecutada = temporal_gettime(cpu->temporizador);
        double rafaga_restante = estimado - rafaga_ejecutada;
        
        log_debug(logger,
            "Evaluando CPU %d: estimado=%f, ejecutado=%ld, restante=%f, nuevo=%f",
            cpu->id,
            estimado,
            rafaga_ejecutada,
            rafaga_restante,
            estimado_del_nuevo_proceso
        );
        
        if (rafaga_restante > estimado_del_nuevo_proceso) {
            if (!cpu_a_desalojar || rafaga_restante > rafaga_restante_maxima) {
                cpu_a_desalojar = cpu;
                rafaga_restante_maxima = rafaga_restante;
            }
        }
        pthread_mutex_unlock(&cpu->mutex);
    }
    
    if(cpu_a_desalojar){
        log_debug(logger, 
            "Se seleccionó la CPU %d para desalojo del proceso %d (Restante = %f > Estimado nuevo = %f)", 
            cpu_a_desalojar->id, 
            obtener_pid(cpu_a_desalojar->proceso_en_ejecucion), 
            rafaga_restante_maxima, 
            estimado_del_nuevo_proceso
        );
    }
    
    pthread_mutex_unlock(&mutex_lista_cpus);
    return cpu_a_desalojar;
}