#ifndef KERNEL_MEMORIA_H
#define KERNEL_MEMORIA_H
 
#include "kernel_planificacion.h"
#include "kernel_comunicaciones.h"
#include "kernel_cpu.h"
#include "kernel_utils.h"
#include "kernel_pcb.h"
 
/* desaloja todas las CPUs ocupadas enviando una interrupción de compactación */
void desalojar_todas_las_cpus(void);
 
/* maneja la syscall MEM_ALLOC:
  pide al KM que cree el segmento
  si no hay espacio contiguo, coordina la compactacion
 si no hay memoria, finaliza el proceso */
void handle_mem_alloc(t_pcb* pcb, int id_seg, int tamanio, int socket_cpu);
 
/* maneja la syscall MEM_FREE:
 pide al KM que libere el segmento
  el proceso sigue ejecutando */
void handle_mem_free(t_pcb* pcb, int id_seg, int socket_cpu);
 
#endif
 