#ifndef PAGINACION_H
#define PAGINACION_H    

#include "commons/collections/list.h"
#include "metricas.h"

void inicializar_bit_map();
t_list* inicializar_paginacion(int tamanio);
void liberar_paginacion(t_list* tabla_raiz);
int obtener_marco(t_list* tabla_raiz, int* entradas, t_metricas* metricas);
t_list* obtener_marcos(t_list* tabla_raiz);

#endif

