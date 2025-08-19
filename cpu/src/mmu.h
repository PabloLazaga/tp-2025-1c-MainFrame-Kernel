#ifndef MMU_H
#define MMU_H

int calcular_pagina(int direccion_logica);
int calcular_desplazamiento(int direccion_logica);
int* calcular_entradas_tablas(int pagina);
int calcular_direccion_fisica(int marco, int desplazamiento);
int obtener_marco(int pid, int pagina);

#endif