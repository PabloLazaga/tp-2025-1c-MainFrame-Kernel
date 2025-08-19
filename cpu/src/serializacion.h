#ifndef SERIALIZACION_H
#define SERIALIZACION_H

#include "utils/serializacion.h"

t_paquete* serializar_handshake_memoria();
t_paquete* serializar_handshake_kernel_dispatch(int id);
t_paquete* serializar_handshake_kernel_interrupt(int id);
t_paquete* serializar_syscall_io(int pid, int pc, char* dispositivo, int tiempo);
t_paquete* serializar_syscall_init_proc(int pid, int pc, char* path, int tamanio);
t_paquete* serializar_syscall_dump_memory(int pid, int pc);
t_paquete* serializar_syscall_exit(int pid, int pc);
t_paquete* serializar_desalojo(int pid, int pc);
t_paquete* serializar_solicitar_instruccion(int pid, int pc);
t_paquete* serializar_acceso_tablas(int pid, int* entradas, int cantidad_niveles);
t_paquete* serializar_write(int pid, int direccion_fisica, char* datos);
t_paquete* serializar_read(int pid, int direccion_fisica, int tamanio);

#endif