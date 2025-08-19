#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>

#include "commons/log.h"
#include "commons/collections/list.h"
#include "commons/string.h"
#include "commons/temporal.h"

#include "utils/serializacion.h"

#include "proceso.h"
#include "config.h"
#include "memoria.h"
#include "metricas.h"
#include "paginacion.h"
#include "serializacion.h"
#include "swap.h"

typedef struct {
    t_paquete* instruccion_serializada;
    char* instruccion_string;
} t_instruccion;

typedef struct {
    int pid;
    int tamanio;
    char* path;
    t_list* tabla_raiz;
    t_metricas* metricas;
    t_list* instrucciones;
    t_list* marcos_en_swap;
    pthread_mutex_t mutex;
} t_proceso;

extern t_log* logger;
static t_list* list_procesos;
static pthread_mutex_t mutex_list_procesos = PTHREAD_MUTEX_INITIALIZER;

static void _enlistar_proceso(t_proceso* proceso);
static t_proceso* _deslistar_proceso(int pid);
static t_proceso* _obtener_proceso(int pid);

static void _obtener_instrucciones(t_list* instrucciones, char* path);
static t_instruccion* _parsear_instruccion(char* instruccion_str);
static void _liberar_instrucciones(t_list* instrucciones);

void inicializar_procesos(){
    list_procesos = list_create();
}

bool crear_proceso(int pid, char* path, int tamanio){
    bool hay_espacio = reservar_memoria(tamanio);
    
    if (!hay_espacio){
        return false;
    }

    t_proceso* proceso = malloc(sizeof(*proceso));
    proceso->pid = pid;
    proceso->tamanio = tamanio;
    proceso->path = strdup(path);
    proceso->tabla_raiz = inicializar_paginacion(tamanio);
    proceso->metricas = inicializar_metricas();
    proceso->instrucciones = list_create();
    _obtener_instrucciones(proceso->instrucciones, path);
    pthread_mutex_init(&proceso->mutex, NULL); 

    _enlistar_proceso(proceso);

    log_info(logger, "## PID: %d - Proceso Creado - Tamaño: %d", pid, tamanio);

    return true;
}

static void _enlistar_proceso(t_proceso* proceso){
    pthread_mutex_lock(&mutex_list_procesos);
    list_add(list_procesos, proceso);
    pthread_mutex_unlock(&mutex_list_procesos);
}

static t_proceso* _deslistar_proceso(int pid){
    pthread_mutex_lock(&mutex_list_procesos);
    for (int i = 0; i < list_size(list_procesos); i++) {
        t_proceso* proceso = list_get(list_procesos, i);
        if (proceso->pid == pid) {
            list_remove_element(list_procesos, proceso);
            pthread_mutex_unlock(&mutex_list_procesos);
            return proceso;
        }
    }
    pthread_mutex_unlock(&mutex_list_procesos);

    return NULL;
}

static t_proceso* _obtener_proceso(int pid){
    pthread_mutex_lock(&mutex_list_procesos);
    for (int i = 0; i < list_size(list_procesos); i++) {
        t_proceso* proceso = list_get(list_procesos, i);
        if (proceso->pid == pid) {
            pthread_mutex_unlock(&mutex_list_procesos);
            return proceso;
        }
    }
    pthread_mutex_unlock(&mutex_list_procesos);

    return NULL;
}

static void _obtener_instrucciones(t_list* instrucciones, char* path){
    char* path_completo;
    path_completo = string_duplicate(obtener_path_instrucciones());
    string_append(&path_completo, path);

    FILE* file = fopen(path_completo, "r");

    if (!file){
        log_error(logger, "No se pudo abrir el archivo %s: %s", path_completo, strerror(errno));
        free(path_completo);
        return;
    }

    char* linea = NULL;
    size_t n = 0;
    ssize_t bytes_leidos;    
    
    while ((bytes_leidos = getline(&linea, &n, file)) != -1) {
        t_instruccion* instruccion = _parsear_instruccion(linea);
        list_add(instrucciones, instruccion);
    }

    fclose(file);
    free(linea);
    free(path_completo);
}

static t_instruccion* _parsear_instruccion(char* instruccion_str){
	instruccion_str[strcspn(instruccion_str, "\n")] = '\0'; // elimina el \n del char para poder hacer el strcmp.
	char* estado; // strtok_r es MT-Safe, para poder serlo necesita almacenar en una variable el estado anterior del string.
	char* tipo_de_instruccion = strtok_r(instruccion_str, " ", &estado);
	//string_to_upper(instruccion_str);
	
	t_instruccion* instruccion = malloc(sizeof(*instruccion));
	
	if (strcmp(tipo_de_instruccion, "NOOP") == 0){
		log_debug(logger, "NOOP");
		instruccion->instruccion_serializada = serializar_instruccion_noop();
		instruccion->instruccion_string = string_from_format("%s", tipo_de_instruccion);
	}

	else if (strcmp(tipo_de_instruccion, "WRITE") == 0){
		char* arg1 = strtok_r(NULL, " ", &estado);
		char* arg2 = strtok_r(NULL, " ", &estado);
		
		if (arg1 == NULL || arg2 == NULL) {
        	log_error(logger, "WRITE requiere 2 argumentos (dirección y datos)");
        	return NULL;
    	}

		char* endptr; // direccion de memoria que apunta al ultimo char leido con strtol.
		int direccion = strtol(arg1, &endptr, 10); // Si es un numero mayor a 2^31 habra truncamiento (No creo que pase. OJO!). <-- en caso que pase usar long 
		char* datos = arg2;

		if (*endptr != '\0' || direccion < 0) { // si el ultimo caracter leido no es \0 es porque habian caracteres. si direccion < 0 es negativo.
    		log_error(logger, "Dirección inválida para WRITE: %s", arg1);
    		return NULL; 
		}

		instruccion->instruccion_serializada = serializar_instruccion_write(direccion, datos);
		instruccion->instruccion_string = string_from_format("%s %d %s", tipo_de_instruccion, direccion, datos);
		
		log_debug(logger, "WRITE %d %s", direccion, datos);
	}

	else if (strcmp(tipo_de_instruccion, "READ") == 0){
		char* arg1 = strtok_r(NULL, " ", &estado);
		char* arg2 = strtok_r(NULL, " ", &estado);
		
		if (arg1 == NULL || arg2 == NULL) {
        	log_error(logger, "READ requiere 2 argumentos (dirección y tamanio)");
        	return NULL;
    	}

		char* endptr;

		int direccion = strtol(arg1, &endptr, 10);
		if (*endptr != '\0' || direccion < 0) {
    		log_error(logger, "Dirección inválida para READ: %s", arg1);
    		return NULL; 
		}

		int tamanio = strtol(arg2, &endptr, 10);
		if (*endptr != '\0' || tamanio < 0) {
    		log_error(logger, "Tamanio inválido para READ: %s", arg2);
    		return NULL; 
		}
		
		instruccion->instruccion_serializada = serializar_instruccion_read(direccion, tamanio);
		instruccion->instruccion_string = string_from_format("%s %d %d", tipo_de_instruccion, direccion, tamanio);
		
		log_debug(logger, "READ %d %d", direccion, tamanio);
	}

	else if (strcmp(tipo_de_instruccion, "GOTO") == 0){
		char* arg1 = strtok_r(NULL, " ", &estado);
		if (arg1 == NULL) {
        	log_error(logger, "GOTO requiere un argumento (PC)");
        	return NULL;
    	}
		
		char* endptr;
		int program_counter = strtol(arg1, &endptr, 10);
		
		if (*endptr != '\0' || program_counter < 0) {
    		log_error(logger, "PC inválido para GOTO: %s", arg1);
    		return NULL; 
		}

		instruccion->instruccion_serializada = serializar_instruccion_goto(program_counter);
		instruccion->instruccion_string = string_from_format("%s %d", tipo_de_instruccion, program_counter);
		
		log_debug(logger, "GOTO %d", program_counter);
	}

	else if (strcmp(tipo_de_instruccion, "IO") == 0){
		char* arg1 = strtok_r(NULL, " ", &estado);
		char* arg2 = strtok_r(NULL, " ", &estado);
		
		if (arg1 == NULL || arg2 == NULL) {
        	log_error(logger, "IO requiere 2 argumentos (dispositivo y tiempo)");
        	return NULL;
    	}

		char* endptr;
		char* nombre = arg1;
		int tiempo = strtol(arg2, &endptr, 10);

		if (*endptr != '\0' || tiempo < 0) {
    		log_error(logger, "Tiempo inválido para IO: %s", arg2);
    		return NULL; 
		}

		instruccion->instruccion_serializada = serializar_instruccion_io(nombre, tiempo);
		instruccion->instruccion_string = string_from_format("%s %s %d", tipo_de_instruccion, nombre, tiempo);

		log_debug(logger, "IO %s %d", nombre, tiempo);
	}

	else if (strcmp(tipo_de_instruccion, "INIT_PROC") == 0){
		char* arg1 = strtok_r(NULL, " ", &estado);
		char* arg2 = strtok_r(NULL, " ", &estado);
		
		if (arg1 == NULL || arg2 == NULL) {
        	log_error(logger, "INIT_PROC requiere 2 argumentos (path y tamanio)");
        	return NULL;
    	}
		
		char* endptr;
		char* path = arg1;;
		int tamanio = strtol(arg2, &endptr, 10);

		if (*endptr != '\0' || tamanio < 0) {
    		log_error(logger, "Tamanio inválido para INIT_PROC: %s", arg2);
    		return NULL; 
		}

		instruccion->instruccion_serializada = serializar_instruccion_init_proc(path, tamanio);
		instruccion->instruccion_string = string_from_format("%s %s %d", tipo_de_instruccion, path, tamanio);
		
		log_debug(logger, "INIT_PROC %s %d", path, tamanio);
	}

	else if (strcmp(tipo_de_instruccion, "DUMP_MEMORY") == 0){
		instruccion->instruccion_serializada = serializar_instruccion_dump_memory();
		instruccion->instruccion_string = string_from_format("%s", tipo_de_instruccion);
		log_debug(logger, "DUMP_MEMORY");
	}

	else if (strcmp(tipo_de_instruccion, "EXIT") == 0){
		instruccion->instruccion_serializada = serializar_instruccion_exit();
		instruccion->instruccion_string = string_from_format("%s", tipo_de_instruccion);
		log_debug(logger, "EXIT");
	}

	return instruccion;
}

t_paquete* obtener_instruccion_enpaquetada(int pid, int pc){ 
    t_proceso* proceso = _obtener_proceso(pid);
    pthread_mutex_lock(&proceso->mutex);
    
    t_instruccion* instruccion = list_get(proceso->instrucciones, pc);
    t_paquete* instruccion_serializada = instruccion->instruccion_serializada;
    char* instruccion_str = instruccion->instruccion_string;
    
    retardo_memoria();
    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion_str);
    
    actualizar_instrucciones_solicitadas(proceso->metricas);
    
    pthread_mutex_unlock(&proceso->mutex);
    
    return instruccion_serializada;
}

static void _liberar_instrucciones(t_list* instrucciones){
    while (list_size(instrucciones) > 0) {
        t_instruccion* instruccion = list_remove(instrucciones, 0);
        eliminar_paquete(instruccion->instruccion_serializada);
        free(instruccion->instruccion_string);
        free(instruccion);
    }
    
    list_destroy(instrucciones);
}

int obtener_marco_del_proceso(int pid, int* entradas){
    t_proceso* proceso = _obtener_proceso(pid);
    
    pthread_mutex_lock(&proceso->mutex);
    int marco = obtener_marco(proceso->tabla_raiz, entradas, proceso->metricas);
    pthread_mutex_unlock(&proceso->mutex);
    
    return marco;
}

void escribir_espacio_del_proceso(int pid, int direccion_fisica, char* datos){
    t_proceso* proceso = _obtener_proceso(pid);
    pthread_mutex_lock(&proceso->mutex);
    escribir_memoria(direccion_fisica, datos);
    actualizar_escrituras(proceso->metricas);
    pthread_mutex_unlock(&proceso->mutex);
}

char* leer_espacio_del_proceso(int pid, int direccion_fisica, int tamanio){
    t_proceso* proceso = _obtener_proceso(pid);
    pthread_mutex_lock(&proceso->mutex);
    char* datos = leer_string_memoria(direccion_fisica, tamanio);
    actualizar_lecturas(proceso->metricas);
    pthread_mutex_unlock(&proceso->mutex);

    return datos;
}

void suspender_proceso(int pid){
    int tam_pag = obtener_tam_pagina();
    t_proceso* proceso = _obtener_proceso(pid);    
    
    pthread_mutex_lock(&proceso->mutex);
    
    t_list* marcos = obtener_marcos(proceso->tabla_raiz);
    t_list* contenido_marcos = list_create();
    
    for(int i = 0 ; i < list_size(marcos); i++){ 
        int* marco = list_get(marcos, i);
        int direccion_fisica = *(marco) * tam_pag;
        
        void* contenido_marco = leer_memoria_binaria(direccion_fisica, tam_pag);
        list_add(contenido_marcos, contenido_marco);
    }

    proceso->marcos_en_swap = enviar_proceso_a_swap(contenido_marcos);

    liberar_paginacion(proceso->tabla_raiz);
    proceso->tabla_raiz = NULL;
    liberar_memoria(proceso->tamanio);
    
    actualizar_bajada_swap(proceso->metricas);

    list_destroy_and_destroy_elements(marcos, free);
    list_destroy_and_destroy_elements(contenido_marcos, free);

    pthread_mutex_unlock(&proceso->mutex);
}

bool reanudar_proceso(int pid){
    int tam_pag = obtener_tam_pagina();
    t_proceso* proceso = _obtener_proceso(pid);
    
    pthread_mutex_lock(&proceso->mutex);

    if(!reservar_memoria(proceso->tamanio)){
        pthread_mutex_unlock(&proceso->mutex); 
        return false;
    }
  
    proceso->tabla_raiz = inicializar_paginacion(proceso->tamanio);
    t_list* marcos = obtener_marcos(proceso->tabla_raiz);
    t_list* contenido_marcos = obtener_proceso_swap(proceso->marcos_en_swap); 

    for (int i = 0; i < list_size(marcos); i++) {
        int* marco = list_get(marcos, i);
        void* contenido_marco = list_get(contenido_marcos, i);
        int direccion_fisica = *(marco) * tam_pag;
        escribir_memoria_binaria(direccion_fisica, contenido_marco, obtener_tam_pagina());
    }
    
    list_destroy_and_destroy_elements(marcos, free);
    list_destroy_and_destroy_elements(contenido_marcos, free);
    list_destroy_and_destroy_elements(proceso->marcos_en_swap, free);

    actualizar_subida_memoria(proceso->metricas);
    
    pthread_mutex_unlock(&proceso->mutex);

    return true;
}

void dumpear_proceso(int pid){
    int tam_pag = obtener_tam_pagina();
    t_proceso* proceso = _obtener_proceso(pid);

    pthread_mutex_lock(&proceso->mutex); 

    char* pid_str = string_itoa(proceso->pid);
    char* timestamp = temporal_get_string_time("%H%M%S%MS");
    char* path = string_from_format("%s%s-%s.dmp", obtener_dump_path(), pid_str, timestamp);

    FILE* file = fopen(path, "w");

    if (!file) {
        log_error(logger, "No se pudo crear el archivo dump: %s", path);
        free(pid_str);
        free(timestamp);
        free(path);
        return;
    }
    
    t_list* marcos = obtener_marcos(proceso->tabla_raiz);
    for (int i = 0 ; i < list_size(marcos); i++) { 
        int* marco = list_get(marcos, i);
        int direccion_fisica = (*marco) * tam_pag;
        void* contenido_marco = leer_memoria_binaria(direccion_fisica, tam_pag);
        
        fwrite(contenido_marco, tam_pag, 1, file);
        
        free(contenido_marco);
    }

    fclose(file);
    list_destroy_and_destroy_elements(marcos, free);
    free(pid_str);
    free(timestamp);
    free(path);

    pthread_mutex_unlock(&proceso->mutex);
}

void finalizar_proceso(int pid){
    t_proceso* proceso = _deslistar_proceso(pid);
    
    pthread_mutex_lock(&proceso->mutex);

    log_info(logger, "PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",
        proceso->pid,
        obtener_acceso_tabla_de_paginas(proceso->metricas),
        obtener_instrucciones_solicitadas(proceso->metricas),
        obtener_bajada_swap(proceso->metricas),
        obtener_subida_memoria(proceso->metricas),
        obtener_lecturas(proceso->metricas),
        obtener_escrituras(proceso->metricas)
    );
    
    free(proceso->path);
    
    liberar_metricas(proceso->metricas);

    _liberar_instrucciones(proceso->instrucciones);
   
    liberar_paginacion(proceso->tabla_raiz);

    liberar_memoria(proceso->tamanio);

    pthread_mutex_unlock(&proceso->mutex);
    pthread_mutex_destroy(&proceso->mutex);

    free(proceso);
}