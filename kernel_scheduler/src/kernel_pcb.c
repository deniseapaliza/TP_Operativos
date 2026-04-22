#include "kernel_pcb.h"
#include <stdlib.h>

t_pcb* crear_pcb(int pid) {
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->pid = pid;
    pcb->prioridad = 0;
    pcb->prioridad_actual = 0;
    pcb->estado = NEW;
    pcb->program_counter = 0;
    pcb ->tiempo_ejecutado = 0;
    //pcb->esperando_recurso = NULL;
    return pcb;
}