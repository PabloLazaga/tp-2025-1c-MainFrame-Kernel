#include <pthread.h>
#include <semaphore.h>

#include "commons/log.h"
#include "commons/collections/list.h"
#include "commons/string.h"

#include "planificadores.h"
#include "hilo-memoria.h"
#include "hilo-cpu.h"
#include "proceso.h"
#include "config.h"


extern t_log* logger;

static t_list* list_procesos_new;
static sem_t sem_procesos_new;
static sem_t sem_memoria_disponible_plp;
pthread_mutex_t mutex_list_procesos_new = PTHREAD_MUTEX_INITIALIZER;

static t_list* list_procesos_ready;
static sem_t sem_procesos_ready;
static sem_t sem_grado_multiprocesamiento;
static pthread_mutex_t mutex_list_procesos_ready = PTHREAD_MUTEX_INITIALIZER;

static t_list* list_procesos_susp_ready;
static sem_t sem_procesos_susp_ready;
static sem_t sem_memoria_disponible_pmp;
static pthread_mutex_t mutex_list_procesos_susp_ready = PTHREAD_MUTEX_INITIALIZER;

static void* _planificador_largo_plazo(void* arg);
static void* _planificador_corto_plazo(void* arg);
static void* _planificador_mediano_plazo(void* arg);
static bool _comparar_por_tamanio_ascendente(void* a, void* b);
static bool _comparar_estimaciones(void* a, void* b);


void inicializar_planificador_largo_plazo(char* path, int tamanio){
    list_procesos_new = list_create();
    sem_init(&sem_procesos_new, 0, 0);
    sem_init(&sem_memoria_disponible_plp, 0, 1);

    crear_proceso(path, tamanio);
    
    pthread_t pthread;
    pthread_create(&pthread, NULL, _planificador_largo_plazo, NULL);
    pthread_join(pthread, NULL);
}

void inicializar_planificador_corto_plazo(){
    list_procesos_ready = list_create();
    sem_init(&sem_procesos_ready, 0, 0);
    sem_init(&sem_grado_multiprocesamiento, 0, 0);
    
    pthread_t thread;
    pthread_create(&thread, NULL, _planificador_corto_plazo, NULL);
    pthread_detach(thread);
}

void incializar_planificador_mediano_plazo(){
    list_procesos_susp_ready = list_create();
   
    sem_init(&sem_procesos_susp_ready, 0, 0);
    sem_init(&sem_memoria_disponible_pmp, 0, 0);
    
    pthread_t pthread;
    pthread_create(&pthread, NULL, _planificador_mediano_plazo, NULL);
    pthread_detach(pthread);
}


static void* _planificador_largo_plazo(void* arg){
    while (true) {
        sem_wait(&sem_memoria_disponible_plp);
        sem_wait(&sem_procesos_new);
        pthread_mutex_lock(&mutex_list_procesos_new);
        pthread_mutex_lock(&mutex_list_procesos_susp_ready); 
        
        t_proceso* proceso = list_get(list_procesos_new, 0);
        
        if (!list_is_empty(list_procesos_susp_ready)){
            pthread_mutex_unlock(&mutex_list_procesos_susp_ready); 
            pthread_mutex_unlock(&mutex_list_procesos_new);
            sem_post(&sem_procesos_new);
            continue; 
        }
        
        if (enviar_inicializar_proceso_a_memoria(obtener_pid(proceso), obtener_path(proceso), obtener_tamanio(proceso)) == ERROR){
            pthread_mutex_unlock(&mutex_list_procesos_susp_ready); 
            pthread_mutex_unlock(&mutex_list_procesos_new);
            sem_post(&sem_procesos_new);
            continue; 
        }
        
        list_remove_element(list_procesos_new, proceso);
        agregar_proceso_a_ready(proceso);

        pthread_mutex_unlock(&mutex_list_procesos_susp_ready); 
        pthread_mutex_unlock(&mutex_list_procesos_new);
        sem_post(&sem_memoria_disponible_plp); 
    }
    return NULL;
}

static void* _planificador_corto_plazo(void* arg){ 
    while (true) {
        sem_wait(&sem_grado_multiprocesamiento);
        sem_wait(&sem_procesos_ready);
        pthread_mutex_lock(&mutex_list_procesos_ready);
        
        t_proceso* proceso = list_remove(list_procesos_ready, 0);
        asignar_cpu(proceso);
        cambiar_estado(proceso, EXEC);
        
        pthread_mutex_unlock(&mutex_list_procesos_ready);      
    }
    return NULL;
}

static void* _planificador_mediano_plazo(void* arg){
    while (true){
        sem_wait(&sem_memoria_disponible_pmp); 
        sem_wait(&sem_procesos_susp_ready);
        pthread_mutex_lock(&mutex_list_procesos_susp_ready); 
        
        t_proceso* proceso = list_get(list_procesos_susp_ready, 0);
        if (enviar_reanudar_proceso_a_memoria(obtener_pid(proceso)) == ERROR){
            pthread_mutex_unlock(&mutex_list_procesos_susp_ready); 
            sem_post(&sem_procesos_susp_ready);
            continue;
        }

        list_remove_element(list_procesos_susp_ready, proceso);
        agregar_proceso_a_ready(proceso);
        
        if (list_is_empty(list_procesos_susp_ready)){
            sem_post(&sem_memoria_disponible_plp); 
        }        
        
        pthread_mutex_unlock(&mutex_list_procesos_susp_ready); 
        sem_post(&sem_memoria_disponible_pmp); 
    }
    return NULL;
}


void agregar_proceso_a_new(t_proceso* proceso){
    int posisicion;
    char* algoritmo = obtener_algoritmo_ingreso_a_ready();    
    
    pthread_mutex_lock(&mutex_list_procesos_new);
    pthread_mutex_lock(&mutex_list_procesos_susp_ready);

    if (string_equals_ignore_case(algoritmo, "FIFO")) {
        posisicion = list_add(list_procesos_new, proceso);
    } else if (string_equals_ignore_case(algoritmo, "PMCP")) {
        posisicion = list_add_sorted(list_procesos_new, proceso, _comparar_por_tamanio_ascendente);
    }
    
    if (posisicion != 0){
        pthread_mutex_unlock(&mutex_list_procesos_susp_ready);
        pthread_mutex_unlock(&mutex_list_procesos_new);
        sem_post(&sem_procesos_new);
        return;
    }

    if (!list_is_empty(list_procesos_susp_ready)){
        pthread_mutex_unlock(&mutex_list_procesos_susp_ready);
        pthread_mutex_unlock(&mutex_list_procesos_new);
        sem_post(&sem_procesos_new);
        return;
    }

    if (enviar_inicializar_proceso_a_memoria(obtener_pid(proceso), obtener_path(proceso), obtener_tamanio(proceso)) == ERROR){
        pthread_mutex_unlock(&mutex_list_procesos_susp_ready);
        pthread_mutex_unlock(&mutex_list_procesos_new);
        sem_post(&sem_procesos_new);
        return;
    }
        
    list_remove_element(list_procesos_new, proceso);
    agregar_proceso_a_ready(proceso);

    pthread_mutex_unlock(&mutex_list_procesos_susp_ready);
    pthread_mutex_unlock(&mutex_list_procesos_new);
}

void agregar_proceso_a_ready(t_proceso* proceso){ 
    char* algoritmo = obtener_algoritmo_corto_plazo();
    
    pthread_mutex_lock(&mutex_list_procesos_ready);
    
    if (string_equals_ignore_case(algoritmo, "FIFO")) {
        list_add(list_procesos_ready, proceso);
    } else if (string_equals_ignore_case(algoritmo, "SJF")) {
        list_add_sorted(list_procesos_ready, proceso, _comparar_estimaciones);
    } else if (string_equals_ignore_case(algoritmo, "SRT")) {
        list_add_sorted(list_procesos_ready, proceso, _comparar_estimaciones);
        desalojo(obtener_estimado(proceso));
    }

    cambiar_estado(proceso, READY);
    
    pthread_mutex_unlock(&mutex_list_procesos_ready);
    sem_post(&sem_procesos_ready);
}

void agregar_proceso_a_susp_ready(t_proceso* proceso){
    int posicion;
    char* algoritmo = obtener_algoritmo_ingreso_a_ready();
    
    pthread_mutex_lock(&mutex_list_procesos_susp_ready);

    if (string_equals_ignore_case(algoritmo, "FIFO")){
        posicion = list_add(list_procesos_susp_ready, proceso);
    } else if (string_equals_ignore_case(algoritmo, "PMCP")) {
        posicion = list_add_sorted(list_procesos_susp_ready, proceso, _comparar_por_tamanio_ascendente);
    }

    cambiar_estado(proceso, SUSP_READY);
    
    if (posicion != 0){
        pthread_mutex_unlock(&mutex_list_procesos_susp_ready);
        sem_post(&sem_procesos_susp_ready);
        return;
    }
    
    if (enviar_reanudar_proceso_a_memoria(obtener_pid(proceso)) == ERROR){
        pthread_mutex_unlock(&mutex_list_procesos_susp_ready);
        sem_post(&sem_procesos_susp_ready);
        return;
    }

    list_remove_element(list_procesos_susp_ready, proceso);
    agregar_proceso_a_ready(proceso);

    pthread_mutex_unlock(&mutex_list_procesos_susp_ready);
}

static bool _comparar_por_tamanio_ascendente(void* a, void* b){
    t_proceso* proc_a = (t_proceso*) a;
    t_proceso* proc_b = (t_proceso*) b;
    return obtener_tamanio(proc_a) < obtener_tamanio(proc_b);
}

static bool _comparar_estimaciones(void* a, void* b){
    t_proceso* proc_a = (t_proceso*)a;
    t_proceso* proc_b = (t_proceso*)b;
    return obtener_estimado(proc_a) < obtener_estimado(proc_b);
}

void incrementar_multiprocesamiento(){
    sem_post(&sem_grado_multiprocesamiento);
}

void notificar_liberacion_memoria(){
    sem_post(&sem_memoria_disponible_pmp);   
    sem_post(&sem_memoria_disponible_plp);
}

// largo plazo --> susp_ready debe estar vacia
    // 1. Llega un proceso a la posicion 0
    // 2. Se libera memoria por exit o por suspencion de proceso

// mediano plazo --> sin restricciones
    // 1. Llega un proceso a la posicion 0
    // 2. Se libera memoria por exit o por suspencion de proceso