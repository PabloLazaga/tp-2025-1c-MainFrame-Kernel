#include <stdlib.h>

#include "utils/estructuras.h"
#include "utils/deserializacion.h"

#include "deserializacion.h"

static t_deserializado* _deserializar_inicializar_proceso(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = INICIALIZAR_PROCESO;
    deserializado->payload.incializar_proceso.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.incializar_proceso.path = obtener_un_string(payload, &offset);
    deserializado->payload.incializar_proceso.tamanio = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_solicitar_instruccion(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = SOLICITAR_INSTRUCCION;
    deserializado->payload.solicitar_instruccion.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.solicitar_instruccion.pc = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_finalizar_proceso(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = FINALIZAR_PROCESO;
    deserializado->payload.finalizar_proceso.pid = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_write(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = WRITE;
    deserializado->payload.write.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.write.direccion_fisica = obtener_un_entero(payload, &offset);
    deserializado->payload.write.datos = obtener_un_string(payload, &offset);
    
    return deserializado;
}

static t_deserializado* _deserializar_read(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;
    
    deserializado->header = READ;
    deserializado->payload.read.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.read.direccion_fisica = obtener_un_entero(payload, &offset);
    deserializado->payload.read.tamanio = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_acceso_tablas(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = ACCESO_TABLAS;
    deserializado->payload.acceso_tablas.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.acceso_tablas.entradas = (int*) obtener_un_void(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_reanudar_proceso(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = REANUDAR_PROCESO;
    deserializado->payload.reanudar_proceso.pid = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_suspender_proceso(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = SUSPENDER_PROCESO;
    deserializado->payload.suspender_proceso.pid = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_memory_dump(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = MEMORY_DUMP;
    deserializado->payload.memory_dump.pid = obtener_un_entero(payload, &offset);

    return deserializado;

}

t_deserializado* deserializar(t_header header, void* payload){ // Faltan deserializar mas .... Si el mensaje tiene argumentos agregarlos a t_deserializado 
    t_deserializado* deserializado = NULL;

    switch (header) {
        case INICIALIZAR_PROCESO: {
            deserializado = _deserializar_inicializar_proceso(payload);
            break;
        }
    
        case FINALIZAR_PROCESO: {
            deserializado = _deserializar_finalizar_proceso(payload);
            break;
        }
        
        case REANUDAR_PROCESO: {
            deserializado = _deserializar_reanudar_proceso(payload);
            break;
        } 
        
        case SUSPENDER_PROCESO: {
            deserializado = _deserializar_suspender_proceso(payload);
            break;
        }

        case MEMORY_DUMP: {
            deserializado = _deserializar_memory_dump(payload);
            break;
        }
             
        case SOLICITAR_INSTRUCCION: {
            deserializado = _deserializar_solicitar_instruccion(payload);
            break;
        }   
        
        case WRITE: {
            deserializado = _deserializar_write(payload);
            break;
        }         
        
        case READ: {
            deserializado = _deserializar_read(payload);
            break;
        }         
        
        case ACCESO_TABLAS: {
            deserializado = _deserializar_acceso_tablas(payload);
            break;
        } 

        default: {
            break;
        }
        
    }

    return deserializado;
}

void destruir_deserializado(t_deserializado* deserializado) { // Si los que faltan deserializar tienen internamente campos tipo char* o similar, faltaria agregar la liberacion de ese campo
    if (!deserializado) return;

    switch (deserializado->header) {
        case INICIALIZAR_PROCESO: {
            free(deserializado->payload.incializar_proceso.path);
            break;
        }

        case WRITE: {
            free(deserializado->payload.write.datos);
            break;
        }

        case ACCESO_TABLAS: {
            free(deserializado->payload.acceso_tablas.entradas);
            break;
        }
            
        default: {
            break;
        }
            
    }

    free(deserializado);  
}