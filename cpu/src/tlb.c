#include <stdlib.h>
#include <string.h>

#include "commons/log.h"

#include "tlb.h"
#include "config.h"
typedef struct{
    int pagina;
    int marco;
    bool valido;
    int timestamp; // Para LRU
    int accesos; // Para FIFO
} t_entrada_tlb;

extern t_log* logger;
static t_entrada_tlb* tlb;
static int entradas;
static char* algoritmo;
static int contador_accesos = 0;
static int indice_fifo = 0;

static void _remplazar_entrada(int pid, int pagina, int marco);

void inicializar_tlb(){
    entradas = obtener_entradas_tlb();
    algoritmo = obtener_remplazo_tlb();

    if (!entradas){
        log_debug(logger, "TLB deshabilitada (0 entradas)");
        return;
    }

    tlb = malloc(sizeof(t_entrada_tlb) * entradas);

    for (int i = 0; i < entradas; i++){
        tlb[i].pagina = -1;
        tlb[i].marco = -1;
        tlb[i].valido = false;
        tlb[i].timestamp = 0;
        tlb[i].accesos = 0;
    }
    
    log_debug(logger, "TLB inicializada: %d entradas, algoritmo %s", entradas, algoritmo);
}

bool tlb_esta_habilitada(){
    return entradas != 0;
}

int buscar_en_tlb(int pid, int pagina){
    if (!tlb_esta_habilitada()){
        return -1;
    }
    
    contador_accesos++;

    for (int i = 0; i < entradas; i++){
        if (tlb[i].valido && tlb[i].pagina == pagina){
            tlb[i].timestamp = contador_accesos; 
            tlb[i].accesos++;

            log_info(logger, "PID: %d - TLB HIT - Pagina: %d", pid, pagina);
            
            return tlb[i].marco;
        }
    }
    
    log_info(logger, "PID: %d - TLB MISS - Pagina: %d", pid, pagina);
    
    return -1;
}

void agregar_a_tlb(int pid, int pagina, int marco){
    if (!tlb_esta_habilitada()){
        return;
    }

    contador_accesos++;

    for(int i = 0; i < entradas; i++){
        if (!tlb[i].valido){
            tlb[i].pagina = pagina;
            tlb[i].marco = marco;
            tlb[i].valido = true;
            tlb[i].accesos = 1;
            tlb[i].timestamp = contador_accesos;

            log_info(logger, "TLB: Add pagina %d -> marco %d (entrada libre %d)", pagina, marco, i);
            return;
        }
    }
    _remplazar_entrada(pid, pagina, marco);
}

static void _remplazar_entrada(int pid, int pagina, int marco){
    int victima = 0;

    if (strcmp(algoritmo, "FIFO") == 0){
        victima = indice_fifo;
        indice_fifo = (indice_fifo + 1) % entradas;
    } else if (strcmp(algoritmo, "LRU") == 0){
        int menor_timestamp = tlb[0].timestamp;
        for (int i = 1; i < entradas; i++){
            if (tlb[i].timestamp < menor_timestamp){
                menor_timestamp = tlb[i].timestamp;
                victima = i;
            }
        }
    }

    log_info(logger, "PID: %d TLB replace página %d -> página %d", pid, tlb[victima].pagina, pagina);

    tlb[victima].pagina = pagina;
    tlb[victima].marco = marco;
    tlb[victima].valido = true;
    tlb[victima].timestamp = contador_accesos;
    tlb[victima].accesos = 1;
}

void limpiar_tlb() {
    if (!tlb_esta_habilitada()){
        return;
    }

    for (int i = 0; i < entradas; i++) {
        tlb[i].valido = false;
        tlb[i].pagina = -1;
        tlb[i].marco = -1;
        tlb[i].timestamp = 0;
        tlb[i].accesos = 0;
    }

    indice_fifo = 0;
    contador_accesos = 0;

    log_debug(logger, "TLB limpiada completamente (índices reiniciados)");
}


// La TLB guarda únicamente: PAGINA | MARCO (número de marco físico).
//
// TLB HIT  --> Ya conocemos el #marco: evitamos acceder a las tablas de páginas.
//              Esto evita el retardo de navegación por los niveles (por ejemplo: nivel 1 -> nivel 2).
//
// TLB MISS --> No tenemos el #marco en TLB:
//              -> Debemos solicitarlo a través del acceso a tablas de páginas.
//              -> Una vez que Memoria responde con el #marco, lo almacenamos en la TLB para futuros accesos.
//
// El marco se solicita con la función: solicitar_acceso_tablas
//       Esta función debe interactuar con el módulo Memoria para obtener el marco correspondiente.