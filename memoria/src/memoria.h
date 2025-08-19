#ifndef MEMORIA_H
#define MEMORIA_H

#include <stdbool.h>

void inicializar_memoria();
bool reservar_memoria(int tamanio);
void liberar_memoria(int tamanio);
void escribir_memoria(int direccion_fisica, char* datos);
void escribir_memoria_binaria(int direccion_fisica, void* datos, int tamanio);
char* leer_string_memoria(int direccion_fisica, int tamanio);
void* leer_memoria_binaria(int direccion_fisica, int tamanio);
void retardo_memoria();

#endif
