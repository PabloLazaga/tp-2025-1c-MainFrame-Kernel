#ifndef METRICAS_H
#define METRICAS_H

typedef struct t_metricas t_metricas;

t_metricas* inicializar_metricas();
void actualizar_acceso_tabla_de_paginas(t_metricas* metricas);
void actualizar_instrucciones_solicitadas(t_metricas* metricas);
void actualizar_bajada_swap(t_metricas* metricas);
void actualizar_subida_memoria(t_metricas* metricas);
void actualizar_lecturas(t_metricas* metricas);
void actualizar_escrituras(t_metricas* metricas);
int obtener_acceso_tabla_de_paginas(t_metricas* metricas);
int obtener_instrucciones_solicitadas(t_metricas* metricas);
int obtener_bajada_swap(t_metricas* metricas);
int obtener_subida_memoria(t_metricas* metricas);
int obtener_lecturas(t_metricas* metricas);
int obtener_escrituras(t_metricas* metricas);
void liberar_metricas(t_metricas* metricas);

#endif