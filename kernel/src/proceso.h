#ifndef PROCESO_H
#define PROCESO_H

#include <stdbool.h>

typedef enum {
    NEW ,
    READY,
    EXEC,
    BLOCKED,
    SUSP_READY,
    SUSP_BLOCKED,
    EXIT,
    NUM_ESTADOS,
} t_estado;

typedef struct t_proceso t_proceso;

void crear_proceso(char* path, int tamanio);
void finalizar_proceso(t_proceso* proceso);
void cambiar_estado(t_proceso* proceso, t_estado nuevo_estado);

int obtener_pid(t_proceso* proceso);
int obtener_pc(t_proceso* proceso);
char* obtener_path(t_proceso* proceso);
int obtener_tamanio(t_proceso* proceso);
double obtener_estimado(t_proceso* proceso);

void actualizar_pc(t_proceso* proceso, int pc);
void actualizar_estimacion(t_proceso* proceso, int64_t rafaga);
void actualizar_estimado(t_proceso* proceso, int64_t rafaga_ejecutada);

#endif