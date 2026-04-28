#ifndef PCB_H
#define PCB_H

#include <stdint.h> 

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
    int prioridad_actual; // no se usa aún en CP2 -> desalojo de prioridades
    t_estado estado;

    t_contexto* contexto;

    // para RR
    int tiempo_ejecutado;

    // para IO / bloqueo
    char* recurso_esperando; // mutex o IO

} t_pcb;

t_pcb* crear_pcb(int pid);

#endif