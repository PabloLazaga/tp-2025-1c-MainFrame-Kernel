#ifndef SERIALIZACION_H
#define SERIALIZACION_H

#include "utils/serializacion.h"

t_paquete* serializar_handshake_kernel(char* diapositivo);
t_paquete* serializar_finalizacion_io(int pid);

#endif