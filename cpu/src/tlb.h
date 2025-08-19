#ifndef TLB_H
#define TLB_H

#include <stdbool.h>

void inicializar_tlb();
bool tlb_esta_habilitada();
int buscar_en_tlb(int pid, int pagina);
void agregar_a_tlb(int pid, int pagina, int marco);
void limpiar_tlb();
void destruir_tlb();

#endif