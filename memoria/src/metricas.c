#include <stdlib.h>
#include "metricas.h"

struct t_metricas {
    int acceso_tabla_de_paginas;
    int instrucciones_solicitadas;
    int bajada_swap;
    int subida_memoria;
    int lecturas;
    int escrituras;
};

t_metricas* inicializar_metricas() {
    t_metricas* metricas = malloc(sizeof(*metricas));
    metricas->acceso_tabla_de_paginas = 0;
    metricas->instrucciones_solicitadas = 0;
    metricas->bajada_swap = 0;
    metricas->subida_memoria = 0;
    metricas->lecturas = 0;
    metricas->escrituras = 0;
    
    return metricas;
}

void actualizar_acceso_tabla_de_paginas(t_metricas* metricas) {
    metricas->acceso_tabla_de_paginas += 1;
}

void actualizar_instrucciones_solicitadas(t_metricas* metricas) {
    metricas->instrucciones_solicitadas += 1;
}

void actualizar_bajada_swap(t_metricas* metricas) {
    metricas->bajada_swap += 1;
}

void actualizar_subida_memoria(t_metricas* metricas) {
    metricas->subida_memoria += 1;
}

void actualizar_lecturas(t_metricas* metricas) {
    metricas->lecturas += 1;
}

void actualizar_escrituras(t_metricas* metricas) {
    metricas->escrituras += 1;
}

int obtener_acceso_tabla_de_paginas(t_metricas* metricas) {
    return metricas->acceso_tabla_de_paginas;
}

int obtener_instrucciones_solicitadas(t_metricas* metricas) {
    return metricas->instrucciones_solicitadas;
}

int obtener_bajada_swap(t_metricas* metricas) {
    return metricas->bajada_swap;
}

int obtener_subida_memoria(t_metricas* metricas) {
    return metricas->subida_memoria;
}

int obtener_lecturas(t_metricas* metricas) {
    return metricas->lecturas;
}

int obtener_escrituras(t_metricas* metricas) {
    return metricas->escrituras;
}

void liberar_metricas(t_metricas* metricas) {
    free(metricas);
}