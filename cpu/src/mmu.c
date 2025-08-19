#include <stdlib.h>
#include <math.h>

#include "mmu.h"
#include "tlb.h"
#include "hilo-memoria.h"

int calcular_pagina(int direccion_logica){
    int tamanio_pagina = obtener_tam_pag();
    int pagina = direccion_logica/tamanio_pagina;
    return pagina;
}

int calcular_desplazamiento(int direccion_logica){
    int tamanio_pagina = obtener_tam_pag();
    int desplazamiento = direccion_logica % tamanio_pagina;
    return desplazamiento;
}

int* calcular_entradas_tablas(int pagina){
    int cantidad_niveles = obtener_cantidad_niveles();
    int entradas_por_tabla = obtener_entradas_por_tabla();
    
    int* entradas = malloc(cantidad_niveles * sizeof(int));
    for(int i = 1; i <= cantidad_niveles; i++){
        int divisor = pow(entradas_por_tabla, cantidad_niveles - i);
        int entrada = (pagina / divisor) % entradas_por_tabla;
        entradas[i-1] = entrada;
    }

    return entradas;
}

int calcular_direccion_fisica(int marco, int desplazamiento){
    int tam_pag = obtener_tam_pag();
    int df = marco * tam_pag + desplazamiento;
    return df;
}

int obtener_marco(int pid, int pagina){
    int marco = buscar_en_tlb(pid, pagina);
    if (marco != -1) {
        return marco;
    }

    int* entradas_tabla = calcular_entradas_tablas(pagina);
    marco = solicitar_acceso_tablas(pid, pagina, entradas_tabla);

    agregar_a_tlb(pid, pagina, marco);

    free(entradas_tabla);

    return marco;
}