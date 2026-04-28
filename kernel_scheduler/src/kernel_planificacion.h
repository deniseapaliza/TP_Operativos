#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H
#include <commons/collections/queue.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <commons/log.h>
#include <commons/config.h>
#include "utils/protocolos/protocolo.h"
#include "kernel_pcb.h"
#include "kernel_cpu.h"
#include "utils/conexiones/conexiones.h"

int fd_kernel_memory;
extern t_log* logger;
extern t_config* config;
typedef struct {
    t_pcb* pcb;
    int socket_cpu;
} t_args_quantum;

typedef struct {
    char* nombre;
    int socket;
    bool ocupado;
    t_queue* cola_espera;
}t_io_interfaz;


// init
void iniciar_planificador();

// hilo principal
void* hilo_planificador(void* arg);

// cambios de estado
void pasar_a_ready(t_pcb* pcb);
void pasar_a_exec(t_pcb* pcb);// t_cpu* cpu);
void pasar_a_block(t_pcb* pcb);
void pasar_a_exit(t_pcb* pcb);

// procesos
void iniciar_nuevo_proceso(char* path_instrucciones, uint32_t prioridad);

void pcb_pasar_de_blocked_a_ready(t_pcb* pcbAReady);
void pcb_pasar_de_new_a_ready(t_pcb* pcbAReady);
void pcb_pasar_de_running_a_ready(t_pcb* pcbAReady);
void enviar_interrupcion_cpu(int socket_cpu, int motivo_interrupcion);
void* timer_quantum(void* arg);
void iniciar_quantum(t_pcb* pcb, int socket_cpu);
void planificar_largo_plazo();
void* hilo_planificador_corto_plazo(void* arg);
void solicitar_creacion_en_memoria(uint32_t pid, char* path_instrucciones);
void planificador_finalizar_proceso(t_contexto* ctx, int socket_cpu);
void marcar_cpu_libre(int socket_cpu);
void planificador_bloquear_proceso(t_contexto* ctx, int tiempo_bloqueo, int socket_cpu);
t_io_interfaz* buscar_interfaz(char* nombre_buscado);
void planificador_desbloquear_proceso(int pid);

#endif