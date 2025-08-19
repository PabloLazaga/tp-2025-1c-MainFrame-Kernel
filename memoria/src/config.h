#ifndef CONFIG_H
#define CONFIG_H

void inicializar_config(char* path_config);
char* obtener_puerto_escucha();
int obtener_tam_memoria();
int obtener_tam_pagina();
int obtener_entradas_por_tabla();
int obtener_cantidad_niveles();
int obtener_retardo_memoria();
char* obtener_path_swapfile();
int obtener_retardo_swap();
char* obtener_log_level();
char* obtener_dump_path();
char* obtener_path_instrucciones();
void destruir_config();

#endif