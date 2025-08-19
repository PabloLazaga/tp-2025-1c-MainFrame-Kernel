#ifndef DESERIALIZACION_H
#define DESERIALIZACION_H

#include "utils/estructuras.h"

typedef struct {
    t_tipo_instruccion tipo;
    union {
        struct { int direccion; char* datos; } write;
        struct { int direccion; int tamanio; } read;
        struct { int pc; } _goto;
        struct { char* dispositivo; int tiempo; } io;
        struct { char* path; int tamanio; } init_proc;
    } argumentos;
} t_instruccion;

typedef struct {
    t_header header;
    union {
        t_instruccion instruccion; 
        struct { int pid; int pc;} inicializar_proceso;   
        struct { int marco; } respuesta_acceso_tablas;  
        struct { char* datos; } respuesta_read;    
    } payload; 
} t_deserializado;  

t_deserializado* deserializar(t_header header, void* payload);
void destruir_deserializado(t_deserializado* deserializado);

#endif