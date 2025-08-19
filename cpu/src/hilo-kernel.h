#ifndef HILO_KERNEL_H
#define HILO_KERNEL_H

void inicializar_kernel(int id_temp);
void solicitar_syscall_io(int pid, int pc, char* dispositivo, int tiempo);
void solicitar_syscall_init_proc(int pid, int pc, char* path, int tamanio);
void solicitar_syscall_dump_memory(int pid, int pc);
void solicitar_syscall_exit(int pid, int pc);
void solicitar_desalojo(int pid, int pc);

#endif