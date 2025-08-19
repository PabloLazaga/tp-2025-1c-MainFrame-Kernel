#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    char* ip_kernel;
    char* puerto_kernel;
    char* log_level;
} t_config_io;


/**
 * @brief Inicializa la configuración de IO a partir de un archivo.
 * 
 * @param path_config Ruta al archivo de configuración.
 */
void inicializar_config(char* path_config);


/**
 * @brief Libera la memoria asignada a la configuración.
 */
void destruir_config();


char* obtener_ip_kernel();
char* obtener_puerto_kernel();
char* obtener_log_level();

#endif