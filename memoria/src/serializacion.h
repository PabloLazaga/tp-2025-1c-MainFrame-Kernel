#ifndef SERIALIZACION_H
#define SERIALIZACION_H

#include "utils/serializacion.h"

t_paquete* serializar_instruccion_noop();
t_paquete* serializar_instruccion_write(int direccion, char* datos);
t_paquete* serializar_instruccion_read(int direccion, int tamanio);
t_paquete* serializar_instruccion_goto(int program_counter);
t_paquete* serializar_instruccion_io(char* nombre, int tiempo);
t_paquete* serializar_instruccion_init_proc(char* path, int tamanio);
t_paquete* serializar_instruccion_dump_memory();
t_paquete* serializar_instruccion_exit();
t_paquete* serializar_respuesta_handshake_kernel();
t_paquete* serializar_respuesta_handshake_cpu(int tam_pag, int cantidad_niveles, int cantidad_entradas);
t_paquete* serializar_respuesta_handshake_desconocido();
t_paquete* serializar_respuesta_acceso_tablas(int marco);
t_paquete* serializar_respuesta_read(char* datos, int tamanio);
t_paquete* serializar_respuesta_write();

#endif