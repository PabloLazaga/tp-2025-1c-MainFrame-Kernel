#ifndef DESERIALIZACION_H
#define DESERIALIZACION_H

#include "utils/estructuras.h"

typedef struct {
    t_header header;
    union {
        struct { int pid; char* path; int tamanio; } incializar_proceso;
        struct { int pid; int pc; } solicitar_instruccion;
        struct { int pid; } finalizar_proceso;
        struct { int pid; } suspender_proceso;
        struct {int pid; } reanudar_proceso;
        struct {int pid; } memory_dump;
        struct { int pid; int direccion_fisica; char* datos; } write;
        struct { int pid; int direccion_fisica; int tamanio; } read;
        struct { int pid; int* entradas; } acceso_tablas;
    } payload; 
} t_deserializado; 

t_deserializado* deserializar(t_header header, void* payload);
void destruir_deserializado(t_deserializado* solicitud);

#endif
