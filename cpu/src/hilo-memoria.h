#ifndef HILO_MEMORIA_H
#define HILO_MEMORIA_H

#include "deserializacion.h"

void inicializar_memoria();
int obtener_tam_pag();
int obtener_cantidad_niveles();
int obtener_entradas_por_tabla();
t_deserializado* solicitar_instruccion(int pid, int pc);
int solicitar_acceso_tablas(int pid, int pagina, int* entradas);
void solicitar_write(int pid, int direccion_fisica, char* datos);
char* solicitar_read(int pid, int direccion_fisica, int tamanio);

#endif