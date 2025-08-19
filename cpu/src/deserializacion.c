#include <stdlib.h>

#include <commons/log.h>

#include "utils/deserializacion.h"
#include "utils/estructuras.h"

#include "deserializacion.h"

extern t_log* logger;

static t_deserializado* _deserializar_inicializar_proceso(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = INICIALIZAR_PROCESO;
    deserializado->payload.inicializar_proceso.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.inicializar_proceso.pc = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_interrupcion(){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    deserializado->header = INTERRUPCION;
    return deserializado;
}

static t_deserializado* _deserializar_continuar_exec(){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    deserializado->header = CONTINUAR_EXEC;
    return deserializado;
}

static t_deserializado* _deserializar_solicitar_instruccion(void* payload) {
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = RESPUESTA_SOLICITAR_INSTRUCCION;
    
    t_instruccion* instruccion = &deserializado->payload.instruccion;
    instruccion->tipo = obtener_un_entero(payload, &offset);

    switch (instruccion->tipo) {
        case INSTRUCCION_NOOP: {
            break;
        }
        case INSTRUCCION_WRITE: {
            instruccion->argumentos.write.direccion = obtener_un_entero(payload, &offset);
            instruccion->argumentos.write.datos = obtener_un_string(payload, &offset);
            break;
        }
        case INSTRUCCION_READ: {
            instruccion->argumentos.read.direccion = obtener_un_entero(payload, &offset);
            instruccion->argumentos.read.tamanio = obtener_un_entero(payload, &offset);
            break;
        }
        case INSTRUCCION_GOTO: {
            instruccion->argumentos._goto.pc = obtener_un_entero(payload, &offset);
            break;
        }
        case INSTRUCCION_IO: {
            instruccion->argumentos.io.dispositivo = obtener_un_string(payload, &offset);
            instruccion->argumentos.io.tiempo = obtener_un_entero(payload, &offset);
            break;
        }
        case INSTRUCCION_INIT_PROC: {
            instruccion->argumentos.init_proc.path = obtener_un_string(payload, &offset);
            instruccion->argumentos.init_proc.tamanio = obtener_un_entero(payload, &offset);
            break;
        }
        case INSTRUCCION_DUMP_MEMORY: {
            break;
        }
        case INSTRUCCION_EXIT: {
            break;
        }
        default: {
            break;
        }
    }

    return deserializado;
}

static t_deserializado* _deserializar_respuesta_acceso_tablas(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = RESPUESTA_ACCESO_TABLAS;
    deserializado->payload.respuesta_acceso_tablas.marco = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_respuesta_write(){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    //int offset = 0;

    deserializado->header = RESPUESTA_WRITE;

    return deserializado;
}

static t_deserializado* _deserializar_respuesta_read(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = RESPUESTA_READ;
    deserializado->payload.respuesta_read.datos = obtener_un_string(payload, &offset);

    return deserializado;
}

t_deserializado* deserializar(t_header header, void* payload){
    t_deserializado* deserializado = NULL;
    
    switch (header) {
        case INICIALIZAR_PROCESO: {
            deserializado = _deserializar_inicializar_proceso(payload);
            break;
        }
        case INTERRUPCION: {
            deserializado = _deserializar_interrupcion();
            break;
        } 
        case CONTINUAR_EXEC: {
            deserializado = _deserializar_continuar_exec();
            break;
        } 
        case RESPUESTA_SOLICITAR_INSTRUCCION: {
            deserializado = _deserializar_solicitar_instruccion(payload);
            break;
        }
        case RESPUESTA_ACCESO_TABLAS: {
            deserializado = _deserializar_respuesta_acceso_tablas(payload);
            break;
        }
        case RESPUESTA_WRITE: {
            deserializado = _deserializar_respuesta_write();
            break;
        }
        case RESPUESTA_READ: {
            deserializado = _deserializar_respuesta_read(payload);
            break;
        }
        default: {
            break;
        }
    }

    return deserializado;
}

static void _destruir_instruccion(t_instruccion* instruccion){
    switch (instruccion->tipo) {
        case INSTRUCCION_WRITE: {
            free(instruccion->argumentos.write.datos);
            break;
        }
        case INSTRUCCION_IO: {
            free(instruccion->argumentos.io.dispositivo);
            break;
        }
        case INSTRUCCION_INIT_PROC: {
            free(instruccion->argumentos.init_proc.path);
            break;
        }
        default: {
            break;
        }
    }
}

void destruir_deserializado(t_deserializado* deserializado) {
    if (!deserializado) return;

    switch (deserializado->header) {
        case RESPUESTA_SOLICITAR_INSTRUCCION: {
            _destruir_instruccion(&deserializado->payload.instruccion);
            break;
        }
        
        default: {
            break;
        } 
    }
    free(deserializado);
}