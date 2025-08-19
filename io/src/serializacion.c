#include <string.h>

#include "utils/estructuras.h"
#include "utils/serializacion.h"


t_paquete* serializar_handshake_kernel(char* diapositivo){
    t_paquete* paquete = crear_paquete(HANDSHAKE_IO);
    agregar_a_paquete(paquete, diapositivo, strlen(diapositivo)+1);
    return paquete;
}


t_paquete* serializar_finalizacion_io(int pid){
    t_paquete* paquete = crear_paquete(FINALIZACION_IO);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    return paquete;
}


