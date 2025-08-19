#ifndef SERIALIZACION_H
#define SERIALIZACION_H

#include "utils/serializacion.h"

t_paquete* serializar_inicializar_proceso(int pid, char* path, int tamanio);
t_paquete* serializar_suspender_proceso(int pid);
t_paquete* serializar_reanudar_proceso(int pid);
t_paquete* serializar_memory_dump(int pid);
t_paquete* serializar_finalizar_proceso(int pid);
t_paquete* serializar_inicializacion_io(int pid, int tiempo);
t_paquete* serializar_handshake_memoria();
t_paquete* serializar_respuesta_handshake_io();
t_paquete* serializar_respuesta_handshake_cpu_dispatch();
t_paquete* serializar_respuesta_handshake_cpu_interrupt();
t_paquete* serializar_respuesta_handshake_error();
t_paquete* serializar_inicializar_proceso_en_cpu(int pid, int pc);
t_paquete* serializar_continuar_exec();
t_paquete* serializar_desalojo();

#endif