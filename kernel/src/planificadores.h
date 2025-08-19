#ifndef PLANIFICADORES_H
#define PLANIFICADORES_H

#include "proceso.h"

void inicializar_planificador_largo_plazo(char* path, int tamanio);
void inicializar_planificador_corto_plazo();
void incializar_planificador_mediano_plazo();
void agregar_proceso_a_new(t_proceso* proceso);
void agregar_proceso_a_ready(t_proceso* proceso);
void agregar_proceso_a_susp_ready(t_proceso* proceso);
void incrementar_multiprocesamiento();
void notificar_liberacion_memoria();

#endif