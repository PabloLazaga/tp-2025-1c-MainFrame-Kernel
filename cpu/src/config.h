#ifndef CONFIG_H
#define CONFIG_H

void inicializar_config(char* path_config);
void destruir_config();
char* obtener_ip_memoria();
char* obtener_puerto_memoria();
char* obtener_ip_kernel();
char* obtener_puerto_kernel_dispatch();
char* obtener_puerto_kernel_interrupt();
int obtener_entradas_tlb();
char* obtener_remplazo_tlb();
int obtener_entradas_cache();
char* obtener_remplazo_cache();
int obtener_retardo_cache();
char* obtener_log_level();

#endif