#include <stdlib.h>
#include <semaphore.h>
#include <string.h>
#include <pthread.h>

#include "commons/log.h"

#include "cpu.h"
#include "hilo-kernel.h"
#include "hilo-memoria.h"
#include "serializacion.h"
#include "deserializacion.h"
#include "config.h"
#include "mmu.h"
#include "tlb.h"
#include "cache.h"

typedef struct{
    int pid;
    int pc;               
} t_proceso;

extern t_log* logger;
static t_proceso proceso;
static int id;
t_deserializado* instruccion_deserializada; 
static bool check_interrupt_flag;
static pthread_mutex_t mutex_check_interrupt_flag = PTHREAD_MUTEX_INITIALIZER;
static sem_t sem_continuar_exec;

static void _ciclo_de_instruccion();
static void _actualizar_pid(int pid);
static void _actualizar_pc(int pc);
static void _incrementar_pc();
static void _limpiar_instruccion();
static void _limpiar_interrupcion();
static void _fetch();
static void _decode();
static void _exec_noop();
static void _exec_goto(int pc);
static void _exec_write(int direccion_logica, char* datos);
static void _exec_read(int direccion_logica, int tamanio);
static void _exec_io(char* dispositivo, int tiempo);
static void _exec_init_proc(char* path, int tamanio);
static void _exec_dump_memory();
static void _exec_exit();
static void _check_interrupt();


void inicializar_cpu(int id_temp){
    id = id_temp;
    inicializar_memoria();
    inicializar_kernel(id);
    inicializar_cache();
    inicializar_tlb(); 
    sem_init(&sem_continuar_exec, 0, 0);
    _ciclo_de_instruccion();
}

static void _ciclo_de_instruccion(){
    while (true){
        sem_wait(&sem_continuar_exec);
        _fetch();
        _decode();
    }
}

void inicializar_nuevo_proceso(int pid, int pc){
    _actualizar_pid(pid);
    _actualizar_pc(pc);
    _limpiar_interrupcion();
    continuar_exec();
}

static void _actualizar_pid(int pid){
    proceso.pid = pid;
}

static void _actualizar_pc(int pc){
    proceso.pc = pc;
}

static void _incrementar_pc(){
    proceso.pc += 1;
}

static void _limpiar_instruccion(){
    destruir_deserializado(instruccion_deserializada);
    instruccion_deserializada = NULL;
}

void setear_interrupcion(){
    pthread_mutex_lock(&mutex_check_interrupt_flag);
    check_interrupt_flag = true;
    pthread_mutex_unlock(&mutex_check_interrupt_flag);
}

static void _limpiar_interrupcion(){
    pthread_mutex_lock(&mutex_check_interrupt_flag);
    check_interrupt_flag = false;
    pthread_mutex_unlock(&mutex_check_interrupt_flag);
}

static void _fetch(){
    log_info(logger, "## PID: %d - FETCH - Program Counter: %d", proceso.pid, proceso.pc);
    instruccion_deserializada = solicitar_instruccion(proceso.pid, proceso.pc);
    _incrementar_pc();
}

static void _decode(){    
    t_instruccion instruccion = instruccion_deserializada->payload.instruccion;
    
    switch (instruccion.tipo) {
        case INSTRUCCION_NOOP: {
            _exec_noop();
            break;
        } 

        case INSTRUCCION_WRITE: {
            int direccion = instruccion.argumentos.write.direccion;
            char* datos = instruccion.argumentos.write.datos;
            _exec_write(direccion, datos);
            break;
        } 

        case INSTRUCCION_READ: {
            int direccion = instruccion.argumentos.read.direccion;
            int tamanio = instruccion.argumentos.read.tamanio;
            _exec_read(direccion, tamanio);
            break;
        } 

        case INSTRUCCION_GOTO: {
            int pc = instruccion.argumentos._goto.pc;
            _exec_goto(pc);
            break;
        } 

        case INSTRUCCION_IO: {
            char* diapositivo = instruccion.argumentos.io.dispositivo;
            int tiempo = instruccion.argumentos.io.tiempo;
            _exec_io(diapositivo, tiempo);
            break;
        } 

        case INSTRUCCION_INIT_PROC: {
            char* path = instruccion.argumentos.init_proc.path;
            int tamanio = instruccion.argumentos.init_proc.tamanio;
            _exec_init_proc(path, tamanio);
            break;
        } 

        case INSTRUCCION_DUMP_MEMORY: {
            _exec_dump_memory();
            break;
        }

        case INSTRUCCION_EXIT: {
            _exec_exit();
            break;
        } 
    
        default: {
            log_error(logger, "Instruccion desconocida");
            break;
        }
    }

    _limpiar_instruccion();
}

static void _exec_noop(){
    log_info(logger, "## PID: %d - Ejecutando: NOOP", proceso.pid);
    _check_interrupt();
}

static void _exec_goto(int pc){
    log_info(logger, "## PID: %d - Ejecutando: GOTO - %d", proceso.pid, pc);
    _actualizar_pc(pc);
    _check_interrupt();
}

static void _exec_write(int direccion_logica, char* datos) {
    log_info(logger, "## PID: %d - Ejecutando: WRITE - %d %s", proceso.pid, direccion_logica, datos);

    int pagina = calcular_pagina(direccion_logica);
    int desplazamiento = calcular_desplazamiento(direccion_logica);

    bool cache = cache_esta_habilitada();

    if (cache) {
        escribir_en_cache(proceso.pid, pagina, desplazamiento, datos);
    } else {
        int marco = obtener_marco(proceso.pid, pagina);
        int direccion_fisica = calcular_direccion_fisica(marco, desplazamiento);
        solicitar_write(proceso.pid, direccion_fisica, datos);
    }

    _check_interrupt();
}

static void _exec_read(int direccion_logica, int tamanio) {
    log_info(logger, "## PID: %d - Ejecutando: READ - %d %d", proceso.pid, direccion_logica, tamanio);

    int pagina = calcular_pagina(direccion_logica);
    int desplazamiento = calcular_desplazamiento(direccion_logica);
    char* datos = NULL;

    bool cache = cache_esta_habilitada();

    if (cache) {
        datos = leer_en_cache(proceso.pid, pagina, desplazamiento, tamanio);
    } else {
        int marco = obtener_marco(proceso.pid, pagina);
        int direccion_fisica = calcular_direccion_fisica(marco, desplazamiento);
        datos = solicitar_read(proceso.pid, direccion_fisica, tamanio);
    }

    printf("%s\n", datos);
    free(datos);
    _check_interrupt();
}

static void _exec_io(char* dispositivo, int tiempo){
    log_info(logger, "## PID: %d - Ejecutando: IO - %s %d", proceso.pid, dispositivo, tiempo);
    limpiar_cache(proceso.pid);
    limpiar_tlb();
    solicitar_syscall_io(proceso.pid, proceso.pc, dispositivo, tiempo);
}

static void _exec_init_proc(char* path, int tamanio){
    log_info(logger, "## PID: %d - Ejecutando: INIT_PROC - %s %d", proceso.pid, path, tamanio);
    solicitar_syscall_init_proc(proceso.pid, proceso.pc, path, tamanio);
    sem_wait(&sem_continuar_exec);
    _check_interrupt();
}

static void _exec_dump_memory(){
    log_info(logger, "## PID: %d - Ejecutando: DUMP_MEMORY", proceso.pid);
    limpiar_cache(proceso.pid);
    limpiar_tlb();
    solicitar_syscall_dump_memory(proceso.pid, proceso.pc);
}

static void _exec_exit(){
    log_info(logger, "## PID: %d - Ejecutando: EXIT", proceso.pid);
    limpiar_cache(proceso.pid);
    limpiar_tlb();
    solicitar_syscall_exit(proceso.pid, proceso.pc);
}

static void _check_interrupt(){
    pthread_mutex_lock(&mutex_check_interrupt_flag);
    
    if (!check_interrupt_flag){
        pthread_mutex_unlock(&mutex_check_interrupt_flag);
        continuar_exec();
        return;
    }
    
    pthread_mutex_unlock(&mutex_check_interrupt_flag);

    _limpiar_interrupcion();
    limpiar_cache(proceso.pid);
    limpiar_tlb();
    solicitar_desalojo(proceso.pid, proceso.pc);
}

void continuar_exec(){
    sem_post(&sem_continuar_exec);
}