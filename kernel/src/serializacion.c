#include <string.h>

#include "utils/serializacion.h"
#include "utils/estructuras.h"

#include "serializacion.h"


t_paquete* serializar_inicializar_proceso(int pid, char* path, int tamanio){
    t_paquete* paquete = crear_paquete(INICIALIZAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, path, strlen(path)+1);
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    return paquete;
}

t_paquete* serializar_suspender_proceso(int pid){
    t_paquete* paquete = crear_paquete(SUSPENDER_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    return paquete;
}

t_paquete* serializar_reanudar_proceso(int pid){
    t_paquete* paquete = crear_paquete(REANUDAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    return paquete;
}

t_paquete* serializar_memory_dump(int pid){
    t_paquete* paquete = crear_paquete(MEMORY_DUMP);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    return paquete;
}

t_paquete* serializar_finalizar_proceso(int pid){
    t_paquete* paquete = crear_paquete(FINALIZAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    return paquete;
}

t_paquete* serializar_inicializacion_io(int pid, int tiempo){
    t_paquete* paquete = crear_paquete(INICIALIZACION_IO);
    agregar_a_paquete(paquete, &pid, sizeof(pid));
    agregar_a_paquete(paquete, &tiempo, sizeof(tiempo));
    return paquete;
}

t_paquete* serializar_handshake_memoria(){
    t_paquete* paquete = crear_paquete(HANDSHAKE_KERNEL);
    return paquete;
}

t_paquete* serializar_respuesta_handshake_io(){
    t_paquete* paquete = crear_paquete(HANDSHAKE_OK);
    return paquete;
}

t_paquete* serializar_respuesta_handshake_cpu_dispatch(){
    t_paquete* paquete = crear_paquete(HANDSHAKE_OK);
    return paquete;
}

t_paquete* serializar_respuesta_handshake_cpu_interrupt(){
    t_paquete* paquete = crear_paquete(HANDSHAKE_OK);
    return paquete;
}

t_paquete* serializar_respuesta_handshake_error(){
    t_paquete* paquete = crear_paquete(HANDSHAKE_ERROR);
    return paquete;
}

t_paquete* serializar_inicializar_proceso_en_cpu(int pid, int pc){
    t_paquete* paquete = crear_paquete(INICIALIZAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    return paquete;
}

t_paquete* serializar_continuar_exec(){
    t_paquete* paquete = crear_paquete(CONTINUAR_EXEC);
    return paquete;
}

t_paquete* serializar_desalojo(){
    t_paquete* paquete = crear_paquete(INTERRUPCION);
    return paquete;
}