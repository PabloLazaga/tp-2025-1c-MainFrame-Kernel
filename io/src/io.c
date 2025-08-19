#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "commons/log.h"

#include "utils/conexiones.h"
#include "utils/estructuras.h"
#include "utils/serializacion.h"
#include "utils/deserializacion.h"

#include "io.h"
#include "config.h"
#include "serializacion.h"
#include "deserializacion.h"


extern t_log* logger;
static int fd_kernel;
static char* diapositivo;


static int _conectar_con_kernel();
static void _handshake_con_kernel();
static void _atender_kernel();


void inicializar_io(char* diapositivo_temp){
    diapositivo = strdup(diapositivo_temp);
    fd_kernel = _conectar_con_kernel();
    _handshake_con_kernel();
    _atender_kernel();
}

static int _conectar_con_kernel() {
    char* ip_kernel = obtener_ip_kernel();
    char* puerto_kernel = obtener_puerto_kernel();
    int fd_kernel = conectar_a_servidor(ip_kernel, puerto_kernel);

    if (fd_kernel < 0) {
        log_error(logger, "Error al intentar conectar con Kernel en %s:%s", ip_kernel, puerto_kernel);
        exit(EXIT_FAILURE);
        return -1;
    }

    log_debug(logger, "Conexion establecida con Kernel en %s:%s.", ip_kernel, puerto_kernel);
    
    return fd_kernel;
}

static void _handshake_con_kernel(){
    t_paquete* handshake = serializar_handshake_kernel(diapositivo);
    enviar_paquete(handshake, fd_kernel);

    t_header header = obtener_header(fd_kernel);
    void* payload = obtener_payload(fd_kernel);

    destruir_payload(payload);
    
    if (header != HANDSHAKE_OK){
        log_error(logger, "Handshake fallido: Kernel rechazó la conexión");
        close(fd_kernel);
        exit(EXIT_FAILURE);
    }

    log_debug(logger, "Handshake con Kernel establecido");
}

static void _atender_kernel(){
    t_header header;
    void* payload;
    
    int bytes_recibidos = recv(fd_kernel, &header, sizeof(int), MSG_WAITALL);

    while (bytes_recibidos > 0){
        payload = obtener_payload(fd_kernel);
        t_deserializado* deserializado = deserializar(header, payload);

        switch (header) {
            case INICIALIZACION_IO: {
                int pid = deserializado->payload.inicializacion_io.pid;
                int tiempo = deserializado->payload.inicializacion_io.tiempo;
                int tiempo_usegundos = tiempo*1000;
                
                log_info(logger, "## PID: %d - Inicio de IO - Tiempo: %d", pid, tiempo);
                usleep(tiempo_usegundos);
                log_info(logger, "## PID: %d - Fin de IO", pid);
                
                t_paquete* fin_io = serializar_finalizacion_io(pid);
                enviar_paquete(fin_io, fd_kernel); 
                break;
            }
        
            default: {
                break;
            }
        }

        destruir_payload(payload);
        destruir_deserializado(deserializado);
        bytes_recibidos = recv(fd_kernel, &header, sizeof(int), MSG_WAITALL);
    }

    liberar_recursos();
}

void liberar_recursos(){
    free(diapositivo);
    close(fd_kernel);
}