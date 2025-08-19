#ifndef DESERIALIZACION_H
#define DESERIALIZACION_H

#include "utils/estructuras.h"

typedef struct {
    t_header header;
    union {
        struct { int pid; int tiempo ;} inicializacion_io;          
    } payload; 
} t_deserializado; 


t_deserializado* deserializar(t_header header, void* payload);
void destruir_deserializado(t_deserializado* deserializado);

#endif