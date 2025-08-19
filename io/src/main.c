#include <stdlib.h>
#include <signal.h>

#include "commons/log.h"
#include "commons/string.h"

#include "config.h"
#include "io.h"

t_log* logger;


void handle_shutdown(int sig) {
    log_debug(logger, "Iniciando shutdown por Ctrl+C");
    liberar_recursos();
    log_destroy(logger);
    destruir_config();
    exit(EXIT_SUCCESS);
}



int main(int argc, char* argv[]) {    
    signal(SIGINT, handle_shutdown);
    
    inicializar_config(argv[1]);
    
    char* path_log = string_from_format("logs/%s-%s.log", argv[2], argv[3]);

    logger = log_create(path_log, "io", false, log_level_from_string(obtener_log_level()));
    
    if (argc < 4) {
        log_error(logger, "Faltan parametros al momento de instanciar(diapositivo)");
        return EXIT_FAILURE;
    }

    inicializar_io(argv[2]);
    
    log_destroy(logger);
    free(path_log);
    destruir_config();

    return 0;
}
