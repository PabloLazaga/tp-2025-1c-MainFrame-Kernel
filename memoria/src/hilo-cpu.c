#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <string.h>

#include "commons/log.h"
#include "commons/string.h"

#include "utils/estructuras.h"
#include "utils/serializacion.h"
#include "utils/deserializacion.h"

#include "hilo-cpu.h"
#include "proceso.h"
#include "serializacion.h"
#include "deserializacion.h"
#include "config.h"

extern t_log* logger;

void* atender_cpu(void* arg) {
    int fd_cpu = *((int*)arg);
    free(arg); 
    
    t_header header;
    void* payload;
    int bytes_recibidos = recv(fd_cpu, &header, sizeof(int), MSG_WAITALL);
    
    while (bytes_recibidos > 0){
        payload = obtener_payload(fd_cpu);
        t_deserializado* deserializado = deserializar(header, payload);

        switch (header) {
            case SOLICITAR_INSTRUCCION: {
                int pid = deserializado->payload.solicitar_instruccion.pid;
                int pc = deserializado->payload.solicitar_instruccion.pc;
                
                t_paquete* instruccion_enpaquetada = obtener_instruccion_enpaquetada(pid, pc);
                enviar_paquete_sin_eliminar_paquete(instruccion_enpaquetada, fd_cpu);
                break;
            }
            case ACCESO_TABLAS: {
                int pid = deserializado->payload.acceso_tablas.pid;
                int* entradas = deserializado->payload.acceso_tablas.entradas;

                int marco = obtener_marco_del_proceso(pid, entradas);
                
                t_paquete* respuesta_acceso_tablas = serializar_respuesta_acceso_tablas(marco);
                enviar_paquete(respuesta_acceso_tablas, fd_cpu);
                break;
            }
            case WRITE: {
                int pid = deserializado->payload.write.pid;
                int direccion_fisica = deserializado->payload.write.direccion_fisica;
                char* datos = deserializado->payload.write.datos;
                
                log_info(logger, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %ld", pid, direccion_fisica, strlen(datos));

                escribir_espacio_del_proceso(pid, direccion_fisica, datos);
                
                t_paquete* respuesta_write = serializar_respuesta_write();
                enviar_paquete(respuesta_write, fd_cpu);
                break;
            }
            case READ: {
                int pid = deserializado->payload.read.pid;
                int direccion_fisica = deserializado->payload.read.direccion_fisica;
                int tamanio = deserializado->payload.read.tamanio;
                
                log_info(logger, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica, tamanio);
                
                char* datos = leer_espacio_del_proceso(pid, direccion_fisica, tamanio);
                
                t_paquete* respuesta_read = serializar_respuesta_read(datos, tamanio+1);
                enviar_paquete(respuesta_read, fd_cpu);
                
                free(datos);
                break;
            }
            default: {
                log_error(logger, "Header desconocido recibido en CPU: %d", header);
                break;
            }
        }
        
        destruir_payload(payload);
        destruir_deserializado(deserializado);
        bytes_recibidos = recv(fd_cpu, &header, sizeof(int), MSG_WAITALL);
    }

    close(fd_cpu);
    return NULL;
}