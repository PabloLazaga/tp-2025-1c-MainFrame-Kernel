#ifndef PROCESO_H
#define PROCESO_H

#include <stdbool.h>
#include "commons/collections/list.h"
#include "utils/serializacion.h"
#include "metricas.h"

void inicializar_procesos();
bool crear_proceso(int pid, char* path, int tamanio);
t_paquete* obtener_instruccion_enpaquetada(int pid, int pc);
int obtener_marco_del_proceso(int pid, int* entradas);
void escribir_espacio_del_proceso(int pid, int direccion_fisica, char* datos);
char* leer_espacio_del_proceso(int pid, int direccion_fisica, int tamanio);
void suspender_proceso(int pid);
bool reanudar_proceso(int pid);
void dumpear_proceso(int pid);
void finalizar_proceso(int pid);

#endif