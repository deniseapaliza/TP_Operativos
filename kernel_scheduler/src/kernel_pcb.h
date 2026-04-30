#ifndef PCB_H
#define PCB_H

//#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/protocolos/protocolo.h"
#include <stdint.h> 
#include "utils/protocolos/protocolo.h"
#include "utils/conexiones/conexiones.h"

typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCK,
    SUSP_BLOCK,
    SUSP_READY,
    EXIT
} t_estado;

typedef struct {
    uint32_t pid;
    uint32_t prioridad;
    uint32_t program_counter;
    int prioridad_actual; // no se usa aún en CP2 -> desalojo de prioridades
    int tiempo_bloqueo_pendiente;
    t_estado estado;
    t_contexto* contexto;

    // para RR
    int tiempo_ejecutado;
    // para IO / bloqueo
    char* recurso_esperando; // mutex o IO

} t_pcb;

t_pcb* crear_pcb(int pid);

#endif