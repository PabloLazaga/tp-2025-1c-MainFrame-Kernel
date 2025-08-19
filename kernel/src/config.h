#ifndef CONFIG_H
#define CONFIH_H

void inicializar_config(char* path_config);
void liberar_config();
char* obtener_ip_memoria();
char* obtener_puerto_memoria();
char* obtener_puerto_escucha_dispatch();
char* obtener_puerto_escucha_interrupt();
char* obtener_puerto_escucha_io();
char* obtener_algoritmo_corto_plazo();
char* obtener_algoritmo_ingreso_a_ready();
double obtener_alfa();
double obtener_estimacion_inicial();
int obtener_tiempo_suspension();
char* obtener_log_level();


#endif