#ifndef CACHE_H
#define CACHE_H

#include <stdbool.h>

void inicializar_cache();
bool cache_esta_habilitada();
void escribir_en_cache(int pid, int pagina, int desplazamiento, char* dato);
char* leer_en_cache(int pid, int pagina, int desplazamiento, int tamanio_a_leer);
void limpiar_cache(int pid);

#endif