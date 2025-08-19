#include <stdlib.h>

#include "utils/deserializacion.h"
#include "deserializacion.h"

static t_deserializado* _deserializar_syscall_io(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;
    
    deserializado->header = SYSCALL_IO;
    deserializado->payload.syscall_io.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.syscall_io.pc = obtener_un_entero(payload, &offset);
    deserializado->payload.syscall_io.nombre = obtener_un_string(payload, &offset);
    deserializado->payload.syscall_io.tiempo = obtener_un_entero(payload, &offset);
    
    return deserializado;
}

static t_deserializado* _deserializar_syscall_init_proc(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;
    
    deserializado->header = SYSCALL_INIT_PROC;
    deserializado->payload.syscall_init_proc.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.syscall_init_proc.pc = obtener_un_entero(payload, &offset);
    deserializado->payload.syscall_init_proc.path = obtener_un_string(payload, &offset);
    deserializado->payload.syscall_init_proc.tamanio = obtener_un_entero(payload, &offset);
    
    return deserializado;
} 

static t_deserializado* _deserializar_syscall_dump_memory(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = SYSCALL_DUMP_MEMORY;
    deserializado->payload.syscall_dump_memory.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.syscall_dump_memory.pc = obtener_un_entero(payload, &offset);
    
    return deserializado;
} 

static t_deserializado* _deserializar_syscall_exit(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = SYSCALL_EXIT;
    deserializado->payload.syscall_exit.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.syscall_exit.pc = obtener_un_entero(payload, &offset);
    
    return deserializado;
} 

static t_deserializado* _deserializar_handshake_io(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;
    
    deserializado->header = HANDSHAKE_IO;
    deserializado->payload.handshake_io.nombre = obtener_un_string(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_finalizacion_io(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    
    int offset = 0;
    
    deserializado->header = FINALIZACION_IO;
    deserializado->payload.finalizacion_io.pid = obtener_un_entero(payload, &offset);
    
    return deserializado;
} 

static t_deserializado* _deserializar_handshake_cpu_dispatch(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;
    
    deserializado->header = HANDSHAKE_CPU_DISPATCH;
    deserializado->payload.handshake_cpu_dispatch.id = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_handshake_cpu_interrupt(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;
    
    deserializado->header = HANDSHAKE_CPU_INTERRUPT;
    deserializado->payload.handshake_cpu_interrupt.id = obtener_un_entero(payload, &offset);

    return deserializado;
}

static t_deserializado* _deserializar_desalojo(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;

    deserializado->header = DESALOJO;
    deserializado->payload.syscall_exit.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.syscall_exit.pc = obtener_un_entero(payload, &offset);
    
    return deserializado;
} 

t_deserializado* deserializar(t_header header, void* payload){
    t_deserializado* deserializado = NULL;
    
    switch (header) {
        case SYSCALL_IO: {
            deserializado = _deserializar_syscall_io(payload);
            break;
        }

        case SYSCALL_INIT_PROC: {
            deserializado = _deserializar_syscall_init_proc(payload);
            break;
        }
        
        case SYSCALL_DUMP_MEMORY: {
            deserializado = _deserializar_syscall_dump_memory(payload);
            break;
        }

        case SYSCALL_EXIT: {
            deserializado = _deserializar_syscall_exit(payload);
            break;
        }

        case HANDSHAKE_IO: {
            deserializado = _deserializar_handshake_io(payload);
            break;
        }
        
        case FINALIZACION_IO: {
            deserializado = _deserializar_finalizacion_io(payload);
            break;
        }

        case HANDSHAKE_CPU_INTERRUPT: {
            deserializado = _deserializar_handshake_cpu_interrupt(payload);
            break;
        }

        case HANDSHAKE_CPU_DISPATCH: {
            deserializado = _deserializar_handshake_cpu_dispatch(payload);
            break;
        }

        case DESALOJO: {
            deserializado = _deserializar_desalojo(payload);
            break;
        }

        default: {
            break;
        }
            
    }

    return deserializado;
}

void destruir_deserializado(t_deserializado* deserializado) {
    if (!deserializado) return;

    switch (deserializado->header) {
        case SYSCALL_IO:
            free(deserializado->payload.syscall_io.nombre);
            break;
            
        case SYSCALL_INIT_PROC:
            free(deserializado->payload.syscall_init_proc.path);
            break;
            
        case HANDSHAKE_IO:
            free(deserializado->payload.handshake_io.nombre);  
            break;
            
        default:
            break;
    }

    free(deserializado);  
}
