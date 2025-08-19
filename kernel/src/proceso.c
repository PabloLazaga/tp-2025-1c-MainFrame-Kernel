#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>
#include <unistd.h>

#include "commons/log.h"
#include "commons/string.h"
#include "commons/temporal.h"

#include "utils/estructuras.h"

#include "proceso.h"
#include "dispositivos_io.h"
#include "hilo-memoria.h"
#include "hilo-cpu.h"
#include "planificadores.h"
#include "config.h"

typedef struct {
    int ingresos_estado[NUM_ESTADOS];
    t_temporal* tiempo_estado[NUM_ESTADOS];
} t_metricas;

typedef struct {
    int pid;
    int pc;
    t_metricas* metricas;
} t_pcb;

typedef struct {
    double estimado;
    double estimado_anterior;
    double alfa;
} t_estimacion;

struct t_proceso {
    char* path;
    int tamanio;
    t_estado estado;
    t_pcb* pcb;
    t_estimacion* estimacion;
};

extern t_log* logger;
static int pid = 0;
static pthread_mutex_t mutex_pid = PTHREAD_MUTEX_INITIALIZER;

static t_pcb* _crear_pcb();
static t_metricas* _inicializar_metricas();
static void _detener_metricas(t_metricas* metricas, t_estado estado);
static void _iniciar_metricas(t_metricas* metricas, t_estado estado);
static long _obtener_tiempo_estado(t_temporal* temporal);
static t_estimacion* _crear_estimacion();
static void _destruir_proceso(t_proceso* proceso);

void crear_proceso(char* path, int tamanio){
    t_proceso *proceso = malloc(sizeof(*proceso));
    
    proceso->path = string_duplicate(path);
    proceso->tamanio = tamanio;
    proceso->estado = NEW;
    proceso->pcb = _crear_pcb();
    proceso->estimacion = _crear_estimacion();
    
    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", proceso->pcb->pid);
    
    agregar_proceso_a_new(proceso);
}

static t_pcb* _crear_pcb(){
    t_pcb *pcb = malloc(sizeof(*pcb)); 
    
    pthread_mutex_lock(&mutex_pid);
    pcb->pid = pid++;
    pthread_mutex_unlock(&mutex_pid);
    
    pcb->pc = 0;
    
    pcb->metricas = _inicializar_metricas();

    return pcb;
}

static t_metricas* _inicializar_metricas(){
    t_metricas* metricas = malloc(sizeof(*metricas));

    metricas->ingresos_estado[NEW] = 1;
    metricas->ingresos_estado[READY] = 0;
    metricas->ingresos_estado[EXEC] = 0;
    metricas->ingresos_estado[BLOCKED] = 0;
    metricas->ingresos_estado[EXIT] = 0;
    metricas->ingresos_estado[SUSP_READY] = 0;
    metricas->ingresos_estado[SUSP_BLOCKED] = 0;

    metricas->tiempo_estado[NEW] = temporal_create();
    metricas->tiempo_estado[READY] = NULL;
    metricas->tiempo_estado[EXEC] = NULL;
    metricas->tiempo_estado[BLOCKED] = NULL;
    metricas->tiempo_estado[SUSP_READY] = NULL;
    metricas->tiempo_estado[SUSP_BLOCKED] = NULL;
    metricas->tiempo_estado[EXIT] = NULL;

    return metricas;
}

static t_estimacion* _crear_estimacion(){
    t_estimacion *estimacion = malloc(sizeof(*estimacion)); 
    estimacion->alfa = obtener_alfa();
    estimacion->estimado = obtener_estimacion_inicial();
    estimacion->estimado_anterior = 0.0;

    return estimacion;
}

void finalizar_proceso(t_proceso* proceso){
    cambiar_estado(proceso, EXIT);
    
    enviar_finalizar_proceso_a_memoria(proceso->pcb->pid);

    long tiempo_total_ready = _obtener_tiempo_estado(proceso->pcb->metricas->tiempo_estado[READY]);
    int ingresos_ready = proceso->pcb->metricas->ingresos_estado[READY];
    double tiempo_promedio_ready = ingresos_ready > 0 ? (double)tiempo_total_ready / ingresos_ready : 0.0;
    
    log_info(logger, "## (%d) - Finaliza el proceso", proceso->pcb->pid);
    
    log_info(logger, "## (%d) - Métricas de estado: "
        "NEW (%d) (%ld ms), "
        "READY (%d) (%ld ms), "
        "EXEC (%d) (%ld ms), "
        "BLOCKED (%d) (%ld ms), "
        "SUSP_READY (%d) (%ld ms), "
        "SUSP_BLOCKED (%d) (%ld ms), "
        "EXIT (%d) (%ld ms)",
        proceso->pcb->pid,
        proceso->pcb->metricas->ingresos_estado[NEW], _obtener_tiempo_estado(proceso->pcb->metricas->tiempo_estado[NEW]),
        proceso->pcb->metricas->ingresos_estado[READY], _obtener_tiempo_estado(proceso->pcb->metricas->tiempo_estado[READY]),
        proceso->pcb->metricas->ingresos_estado[EXEC], _obtener_tiempo_estado(proceso->pcb->metricas->tiempo_estado[EXEC]),
        proceso->pcb->metricas->ingresos_estado[BLOCKED], _obtener_tiempo_estado(proceso->pcb->metricas->tiempo_estado[BLOCKED]),
        proceso->pcb->metricas->ingresos_estado[SUSP_READY], _obtener_tiempo_estado(proceso->pcb->metricas->tiempo_estado[SUSP_READY]),
        proceso->pcb->metricas->ingresos_estado[SUSP_BLOCKED], _obtener_tiempo_estado(proceso->pcb->metricas->tiempo_estado[SUSP_BLOCKED]),
        proceso->pcb->metricas->ingresos_estado[EXIT], _obtener_tiempo_estado(proceso->pcb->metricas->tiempo_estado[EXIT])
    );

    log_debug(logger, "## (%d) Tiempo promedio en READY: %f ms", proceso->pcb->pid, tiempo_promedio_ready);
        
    _destruir_proceso(proceso);
    notificar_liberacion_memoria();
}

static long _obtener_tiempo_estado(t_temporal* temporal){
    if (!temporal) return 0;

    return temporal_gettime(temporal);
}

static void _destruir_proceso(t_proceso* proceso){ 
    for (t_estado estado = NEW; estado < NUM_ESTADOS; estado++){
        if (proceso->pcb->metricas->tiempo_estado[estado]){
            temporal_destroy(proceso->pcb->metricas->tiempo_estado[estado]);
        }
    }
    
    free(proceso->pcb->metricas);
    free(proceso->path);
    free(proceso->pcb);
    free(proceso->estimacion);
    free(proceso);
}

// Cambio de estado
static const char* ESTADO_A_STRING[] = {
    [NEW] = "NEW",
    [READY] = "READY",
    [EXEC] = "EXEC",
    [BLOCKED] = "BLOCKED",
    [SUSP_READY] = "SUSP_READY",
    [SUSP_BLOCKED] = "SUSP_BLOCKED",
    [EXIT] = "EXIT"
};

void cambiar_estado(t_proceso* proceso, t_estado nuevo_estado){
    t_estado estado_anterior = proceso->estado;

    _detener_metricas(proceso->pcb->metricas, estado_anterior);
    _iniciar_metricas(proceso->pcb->metricas, nuevo_estado);

    proceso->estado = nuevo_estado;
    
    log_info(logger, "## (%d) Pasa del estado %s al estado %s", proceso->pcb->pid, ESTADO_A_STRING[estado_anterior], ESTADO_A_STRING[nuevo_estado]);
}

static void _detener_metricas(t_metricas* metricas, t_estado estado){
    temporal_stop(metricas->tiempo_estado[estado]);
}

static void _iniciar_metricas(t_metricas* metricas, t_estado estado){
    metricas->ingresos_estado[estado] += 1; 
    
    if (metricas->tiempo_estado[estado] == NULL) {
        metricas->tiempo_estado[estado] = temporal_create();
        return;
    }
    
    temporal_resume(metricas->tiempo_estado[estado]);
}

// Getters
int obtener_pid(t_proceso* proceso){
    int pid = proceso->pcb->pid;
    return pid;
}

int obtener_pc(t_proceso* proceso){
    int pc = proceso->pcb->pc;
    return pc;
}

char* obtener_path(t_proceso* proceso){
    char* path = proceso->path;
    return path;
}

int obtener_tamanio(t_proceso* proceso){
    int tamanio = proceso->tamanio;
    return tamanio;
}

double obtener_estimado(t_proceso* proceso){
    return proceso->estimacion->estimado;
}

void actualizar_estimacion(t_proceso* proceso, int64_t rafaga){
    double nueva_estimacion = proceso->estimacion->alfa * rafaga + (1 - proceso->estimacion->alfa) * proceso->estimacion->estimado;
    log_debug(logger, "Actualizando estimación: anterior=%f, rafaga=%ld, nuevo=%f", proceso->estimacion->estimado, rafaga, nueva_estimacion);
    proceso->estimacion->estimado_anterior = proceso->estimacion->estimado;
    proceso->estimacion->estimado = nueva_estimacion;
}

void actualizar_estimado(t_proceso* proceso, int64_t rafaga_ejecutada){
    double estimado_actual = proceso->estimacion->estimado;
    proceso->estimacion->estimado -= rafaga_ejecutada;
    log_debug(logger, "Decrementando estimado: antes=%f, rafaga_ejecutada=%ld, ahora=%f", estimado_actual, rafaga_ejecutada, proceso->estimacion->estimado);
}

void actualizar_pc(t_proceso* proceso, int pc){
    proceso->pcb->pc = pc;
}

