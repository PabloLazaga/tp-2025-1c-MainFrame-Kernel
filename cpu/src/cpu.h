#ifndef CPU_H
#define CPU_H

#include "deserializacion.h"

void inicializar_cpu(int id_temp);
void inicializar_nuevo_proceso(int pid, int pc);
void setear_interrupcion();
void continuar_exec();

#endif