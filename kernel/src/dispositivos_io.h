#ifndef DISPOSITIVOS_IO_H
#define DISPOSITIVOS_IO_H

#include "proceso.h"

typedef struct {
    char* nombre;               // Nombre disposito
    int fd;                     // File Descriptor       
    int pid;                    // PID del proceso realizando I/O. -1 si esta vacio
    pthread_mutex_t mutex;      // Mutex para proteger el Dispositivo
} t_dispositivo;

void inicializar_dispositivos();
t_dispositivo* crear_dispositivo(int fd, char* nombre);
void asignar_dispositivo(char* nombre, int tiempo, t_proceso* proceso);
void finaliza_io(t_dispositivo* dispositivo);
void desconexion_dispositivo(t_dispositivo* dispositivo);

#endif