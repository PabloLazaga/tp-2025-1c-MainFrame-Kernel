#include <stdlib.h>
#include <string.h>


#include "commons/log.h"
#include "commons/string.h"

#include "utils/estructuras.h"
#include "utils/serializacion.h"

#include "serializacion.h"

extern t_log* logger;

t_paquete* serializar_instruccion_noop() {
	t_paquete* paquete = crear_paquete(RESPUESTA_SOLICITAR_INSTRUCCION);
	t_tipo_instruccion tipo = INSTRUCCION_NOOP;
	agregar_a_paquete(paquete, &tipo, sizeof(t_tipo_instruccion));
	return paquete;
}

t_paquete* serializar_instruccion_write(int direccion, char* datos) {
	t_paquete* paquete = crear_paquete(RESPUESTA_SOLICITAR_INSTRUCCION);
	t_tipo_instruccion tipo = INSTRUCCION_WRITE;
	agregar_a_paquete(paquete, &tipo, sizeof(t_tipo_instruccion));
	agregar_a_paquete(paquete, &direccion, sizeof(int));
	agregar_a_paquete(paquete, datos, strlen(datos) + 1);
	return paquete;
}

t_paquete* serializar_instruccion_read(int direccion, int tamanio) {
	t_paquete* paquete = crear_paquete(RESPUESTA_SOLICITAR_INSTRUCCION);
	t_tipo_instruccion tipo = INSTRUCCION_READ;
	agregar_a_paquete(paquete, &tipo, sizeof(t_tipo_instruccion));
	agregar_a_paquete(paquete, &direccion, sizeof(int));
	agregar_a_paquete(paquete, &tamanio, sizeof(int));
	return paquete;
}

t_paquete* serializar_instruccion_goto(int program_counter) {
	t_paquete* paquete = crear_paquete(RESPUESTA_SOLICITAR_INSTRUCCION);
	t_tipo_instruccion tipo = INSTRUCCION_GOTO;
	agregar_a_paquete(paquete, &tipo, sizeof(t_tipo_instruccion));
	agregar_a_paquete(paquete, &program_counter, sizeof(int));
	return paquete;
}

t_paquete* serializar_instruccion_io(char* nombre, int tiempo) {
	t_paquete* paquete = crear_paquete(RESPUESTA_SOLICITAR_INSTRUCCION);
	t_tipo_instruccion tipo = INSTRUCCION_IO;
	agregar_a_paquete(paquete, &tipo, sizeof(t_tipo_instruccion));
	agregar_a_paquete(paquete, nombre, strlen(nombre) + 1);
	agregar_a_paquete(paquete, &tiempo, sizeof(int));
	return paquete;
}

t_paquete* serializar_instruccion_init_proc(char* path, int tamanio) {
	t_paquete* paquete = crear_paquete(RESPUESTA_SOLICITAR_INSTRUCCION);
	t_tipo_instruccion tipo = INSTRUCCION_INIT_PROC;
	agregar_a_paquete(paquete, &tipo, sizeof(t_tipo_instruccion));
	agregar_a_paquete(paquete, path, strlen(path) + 1);
	agregar_a_paquete(paquete, &tamanio, sizeof(int));
	return paquete;
}

t_paquete* serializar_instruccion_dump_memory() {
	t_paquete* paquete = crear_paquete(RESPUESTA_SOLICITAR_INSTRUCCION);
	t_tipo_instruccion tipo = INSTRUCCION_DUMP_MEMORY;
	agregar_a_paquete(paquete, &tipo, sizeof(t_tipo_instruccion));
	return paquete;
}

t_paquete* serializar_instruccion_exit() {
    t_paquete* paquete = crear_paquete(RESPUESTA_SOLICITAR_INSTRUCCION);
    t_tipo_instruccion tipo = INSTRUCCION_EXIT;
    agregar_a_paquete(paquete, &tipo, sizeof(t_tipo_instruccion));
    return paquete;
}

t_paquete* serializar_respuesta_handshake_kernel(){
	t_paquete* paquete = crear_paquete(HANDSHAKE_OK);
	return paquete;
}

t_paquete* serializar_respuesta_handshake_cpu(int tam_pag, int cantidad_niveles, int cantidad_entradas){
	t_paquete* paquete = crear_paquete(HANDSHAKE_OK);
	agregar_a_paquete(paquete, &tam_pag, sizeof(tam_pag));
	agregar_a_paquete(paquete, &cantidad_niveles, sizeof(cantidad_niveles));
	agregar_a_paquete(paquete, &cantidad_entradas, sizeof(cantidad_entradas));
	return paquete;
}

t_paquete* serializar_respuesta_handshake_desconocido(){
	t_paquete* paquete = crear_paquete(HANDSHAKE_ERROR);
	return paquete;
}

t_paquete* serializar_respuesta_acceso_tablas(int marco){
    t_paquete* paquete = crear_paquete(RESPUESTA_ACCESO_TABLAS);
	agregar_a_paquete(paquete, &marco, sizeof(int));
	return paquete;
}

t_paquete* serializar_respuesta_read(char* datos, int tamanio){
	t_paquete* paquete = crear_paquete(RESPUESTA_READ);
    agregar_a_paquete(paquete, datos, tamanio);
	return paquete;
}

t_paquete* serializar_respuesta_write(){
    t_paquete *paquete = crear_paquete(RESPUESTA_WRITE);
	return paquete;
}