#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "commons/log.h"

#include "utils/auxiliares.h"

#include "config.h"
#include "hilo-cpu.h"
#include "hilo-memoria.h"
#include "hilo-io.h"
#include "planificadores.h"

t_log* logger;

int main(int argc, char* argv[]) {
    inicializar_config(argv[1]);
    
    char* nombre_prueba = obtener_nombre_log(argv[1]);
    logger = log_create(nombre_prueba, "kernel", false, log_level_from_string(obtener_log_level()));

    if (argc < 4) {
        log_error(logger, "Faltan parametros al momento de instanciar(path, tamanio).");
        exit(EXIT_FAILURE);
    }
    
    char* path = strdup(argv[2]);
    int tamanio = atoi(argv[3]);
    
    inicializar_io();
    inicializar_cpu();
    inicializar_planificador_corto_plazo();
    incializar_planificador_mediano_plazo();
    
    char input[10];
    printf("Presiona Enter para continuar...\n");
    fgets(input, sizeof(input), stdin);  
    inicializar_planificador_largo_plazo(path, tamanio);

    free(nombre_prueba);

    return 0;
}