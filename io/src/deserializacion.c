#include <stdlib.h>

#include "utils/deserializacion.h"

#include "deserializacion.h"

static t_deserializado* _deserializar_inicializacion_io(void* payload){
    t_deserializado* deserializado = malloc(sizeof(*deserializado));
    int offset = 0;
    deserializado->header = INICIALIZACION_IO;
    deserializado->payload.inicializacion_io.pid = obtener_un_entero(payload, &offset);
    deserializado->payload.inicializacion_io.tiempo = obtener_un_entero(payload, &offset);

    return deserializado;
}


t_deserializado* deserializar(t_header header, void* payload){
    t_deserializado* deserializado = NULL;

    switch (header){
        case INICIALIZACION_IO: {
            deserializado = _deserializar_inicializacion_io(payload);
            break;
        }   
            
        
        default: {
            break;
        }
        

    }

    return deserializado;
}


void destruir_deserializado(t_deserializado* deserializado){
    free(deserializado);
}
