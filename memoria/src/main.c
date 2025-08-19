#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include <commons/log.h>

#include "utils/auxiliares.h"

#include "config.h"
#include "memoria.h"

t_log* logger;

int main(int argc, char* argv[]) { 
    inicializar_config(argv[1]);
    
    char* nombre_prueba = obtener_nombre_log(argv[1]);
    logger = log_create(nombre_prueba, "memoria", false, log_level_from_string(obtener_log_level()));

    if (argc < 2) {
        log_error(logger, "Faltan parametros al momento de instanciar(path, tamanio).");
        exit(EXIT_FAILURE);
    }
    
    inicializar_memoria();
    free(nombre_prueba);


    return 0;
}









