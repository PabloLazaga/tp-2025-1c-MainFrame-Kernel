#include <stdlib.h>
#include "commons/string.h"
#include "auxiliares.h"


char* obtener_nombre_log(char* path_config){
    char** partes = string_split(path_config, "/");
    char* nombre_con_ext = string_array_pop(partes);
    string_array_destroy(partes);

    int largo_sin_ext = string_length(nombre_con_ext) - string_length(".config");
    char* nombre_sin_ext = string_substring_until(nombre_con_ext, largo_sin_ext);
    free(nombre_con_ext);

    // Agregamos el directorio "logs/" delante y la extensión ".log"
    char* nombre_log = string_from_format("logs/%s.log", nombre_sin_ext);
    free(nombre_sin_ext);

    return nombre_log;
}