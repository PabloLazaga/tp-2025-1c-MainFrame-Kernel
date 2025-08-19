#ifndef ESTRUCTURAS_C
#define ESTRUCTURAS_C

#include "utils/serializacion.h"

typedef struct {
    t_paquete* instruccion_serializada;
    char* instruccion_string;
} t_instruccion;

#endif