#include <stdlib.h>
#include <stdio.h>

#include "commons/log.h"
#include "commons/string.h"

#include "utils/auxiliares.h"

#include "config.h"
#include "cpu.h"

t_log* logger;

int main(int argc, char* argv[]) {

    inicializar_config(argv[1]);

    if (argc == 1) {
        printf("Faltan parametros al momento de instanciar(id)\n");
        exit(EXIT_FAILURE);
    }

    char* nombre_prueba = obtener_nombre_log(argv[1]);
    logger = log_create(nombre_prueba, "CPU", false, log_level_from_string(obtener_log_level()));
    
    int id = atoi(argv[2]);
    log_debug(logger, "Iniciando CPU con ID %d", id);

    inicializar_cpu(id);
    
    free(nombre_prueba);
    
    return 0;
}