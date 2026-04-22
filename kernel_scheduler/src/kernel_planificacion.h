#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H
#include <commons/collections/queue.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdint.h>

#include "kernel_pcb.h"

// init
void iniciar_planificador();

// hilo principal
void* hilo_planificador(void* arg);

// cambios de estado
void pasar_a_ready(t_pcb* pcb);
void pasar_a_exec(t_pcb* pcb);// t_cpu* cpu);
void pasar_a_block(t_pcb* pcb);
void pasar_a_exit(t_pcb* pcb);
void iniciar_nuevo_proceso(char* path_instrucciones, uint32_t prioridad);
void pcb_pasar_de_blocked_a_ready(t_pcb* pcbAReady);
void pcb_pasar_de_new_a_ready(t_pcb* pcbAReady);
void pcb_pasar_de_running_a_ready(t_pcb* pcbAReady);
#endif