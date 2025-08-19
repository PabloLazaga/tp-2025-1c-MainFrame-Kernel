#ifndef DESERIALIZACION_H
#define DESERIALIZACION_H


#include "utils/estructuras.h"

typedef struct {
    t_header header;
    union {
        struct { int pid; int pc; char* nombre; int tiempo; } syscall_io;
        struct { int pid; int pc; char* path; int tamanio; } syscall_init_proc;
        struct { int pid; int pc; } syscall_dump_memory;
        struct { int pid; int pc; } syscall_exit;
        struct { int pid; int pc;  } desalojo;
        struct { char* nombre; } handshake_io;
        struct { int id; } handshake_cpu_dispatch;
        struct { int id; } handshake_cpu_interrupt;
        struct { int pid; } finalizacion_io;
    } payload;
} t_deserializado;

t_deserializado* deserializar(t_header header, void* payload);
void destruir_deserializado(t_deserializado* deserializado);

#endif