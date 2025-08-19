#ifndef HILO_CPU_H
#define HILO_CPU_H

#include "proceso.h"

void inicializar_cpu();
void asignar_cpu(t_proceso* proceso);
void desalojo(double estimado_del_nuevo_proceso);

#endif