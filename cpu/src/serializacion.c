#include <string.h>

#include "utils/estructuras.h"
#include "utils/serializacion.h"

#include "serializacion.h"

t_paquete* serializar_handshake_memoria(){
	t_paquete* paquete = crear_paquete(HANDSHAKE_CPU);
	return paquete;
}

t_paquete* serializar_handshake_kernel_dispatch(int id){
	t_paquete* paquete = crear_paquete(HANDSHAKE_CPU_DISPATCH);
	agregar_a_paquete(paquete, &id, sizeof(int));
	return paquete;
}

t_paquete* serializar_handshake_kernel_interrupt(int id){
	t_paquete* paquete = crear_paquete(HANDSHAKE_CPU_INTERRUPT);
	agregar_a_paquete(paquete, &id, sizeof(int));
	return paquete;
}

t_paquete* serializar_syscall_io(int pid, int pc, char* dispositivo, int tiempo){
	t_paquete* paquete = crear_paquete(SYSCALL_IO);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, &pc, sizeof(pc));
	agregar_a_paquete(paquete, dispositivo, strlen(dispositivo) + 1);
	agregar_a_paquete(paquete, &tiempo, sizeof(tiempo));
	return paquete;
}

t_paquete* serializar_syscall_init_proc(int pid, int pc, char* path, int tamanio){
	t_paquete* paquete = crear_paquete(SYSCALL_INIT_PROC);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, &pc, sizeof(pc));
	agregar_a_paquete(paquete, path, strlen(path) + 1);
	agregar_a_paquete(paquete, &tamanio, sizeof(tamanio));
	return paquete;
}

t_paquete* serializar_syscall_dump_memory(int pid, int pc){
	t_paquete* paquete = crear_paquete(SYSCALL_DUMP_MEMORY);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, &pc, sizeof(pc));
	return paquete;
}

t_paquete* serializar_syscall_exit(int pid, int pc){
	t_paquete* paquete = crear_paquete(SYSCALL_EXIT);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, &pc, sizeof(pc));
	return paquete;
}

t_paquete* serializar_desalojo(int pid, int pc){
	t_paquete* paquete = crear_paquete(DESALOJO);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, &pc, sizeof(pc));
	return paquete;
}

t_paquete* serializar_solicitar_instruccion(int pid, int pc){
	t_paquete* paquete = crear_paquete(SOLICITAR_INSTRUCCION);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, &pc, sizeof(pc));
	return paquete;
}

t_paquete* serializar_acceso_tablas(int pid, int* entradas, int cantidad_niveles){
	t_paquete* paquete = crear_paquete(ACCESO_TABLAS);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, entradas, cantidad_niveles * sizeof(*entradas));
	return paquete;
}

t_paquete* serializar_write(int pid, int direccion_fisica, char* datos){
	t_paquete* paquete = crear_paquete(WRITE);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, &direccion_fisica, sizeof(direccion_fisica));
	agregar_a_paquete(paquete, datos, strlen(datos)+1);
	return paquete;
}

t_paquete* serializar_read(int pid, int direccion_fisica, int tamanio){
	t_paquete* paquete = crear_paquete(READ);
	agregar_a_paquete(paquete, &pid, sizeof(pid));
	agregar_a_paquete(paquete, &direccion_fisica, sizeof(direccion_fisica));
	agregar_a_paquete(paquete, &tamanio, sizeof(tamanio));
	return paquete;
}