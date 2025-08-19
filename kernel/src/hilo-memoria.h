#ifndef HILO_MEMORIA_H
#define HILO_MEMORIA_H

#include "utils/estructuras.h"

t_header enviar_inicializar_proceso_a_memoria(int pid, char* path, int tamanio);
t_header enviar_suspender_proceso_a_memoria(int pid);
t_header enviar_reanudar_proceso_a_memoria(int pid);
t_header enviar_memory_dump(int pid);
t_header enviar_finalizar_proceso_a_memoria(int pid);

#endif