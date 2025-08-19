#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/socket.h>

#include "commons/log.h"

#include "utils/estructuras.h"
#include "utils/serializacion.h"
#include "utils/deserializacion.h"

#include "hilo-kernel.h"
#include "proceso.h"
#include "deserializacion.h"


extern t_log* logger;


//Inicialización del proceso, Suspensión de proceso, Des-suspensión de proceso, Finalización de proceso, Memory Dump
void* atender_kernel(void* arg) {
    int fd_kernel = *((int*)arg);
    free(arg); 
    
    t_header header;
    void* payload;   
    
    int bytes_recibidos = recv(fd_kernel, &header, sizeof(int), 0);
    while (bytes_recibidos > 0 ){
        
        payload = obtener_payload(fd_kernel);
        t_deserializado* deserializado = deserializar(header, payload);
        switch(header) {
            case INICIALIZAR_PROCESO: {  
                int pid = deserializado->payload.incializar_proceso.pid;
                char* path = deserializado->payload.incializar_proceso.path;
                int tamanio = deserializado->payload.incializar_proceso.tamanio;              
                
                log_debug(logger, "## PID: %d - Inicializar Proceso", pid);
                
                bool proceso_creado = crear_proceso(pid, path, tamanio);
                enviar_header(proceso_creado ? OK : ERROR, fd_kernel);
                break;
            }
            case SUSPENDER_PROCESO: {
                int pid = deserializado->payload.suspender_proceso.pid;
                
                log_debug(logger, "## PID: %d - Suspender Proceso", pid);
                
                suspender_proceso(pid);
                enviar_header(OK, fd_kernel);
                break;
            }
            case REANUDAR_PROCESO: {
                int pid = deserializado->payload.reanudar_proceso.pid;
                
                log_debug(logger, "## PID: %d - Reanudar Proceso", pid);
                
                bool se_pudo_reanudar = reanudar_proceso(pid); 
                enviar_header(se_pudo_reanudar ? OK : ERROR, fd_kernel);
                break;
            }
            case FINALIZAR_PROCESO: {
                int pid = deserializado->payload.finalizar_proceso.pid;
                
                log_debug(logger, "## PID: %d - Finalizar Proceso", pid);
                
                finalizar_proceso(pid);
                enviar_header(OK, fd_kernel);
                break;
            }
            case MEMORY_DUMP: {
                int pid = deserializado->payload.memory_dump.pid;
                
                log_info(logger, "## PID: %d - Memory Dump solicitado", pid);
                
                dumpear_proceso(pid);
                enviar_header(OK, fd_kernel);
                break;
            }
            default: {
                log_error(logger, "Header desconocido recibido en Kernel: %d", header);
            }
        }
        destruir_payload(payload);
        destruir_deserializado(deserializado);
        bytes_recibidos = recv(fd_kernel, &header, sizeof(int), 0);
    }

    close(fd_kernel);

    return NULL;
}
