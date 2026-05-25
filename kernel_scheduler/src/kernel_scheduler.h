#ifndef KERNEL_SCHEDULER_H
#define KERNEL_SCHEDULER_H


#include "kernel_planificacion.h"
#include "kernel_pcb.h"
#include "kernel_io.h"
#include "kernel_utils.h"

#include "kernel_inicializador.h"
#include "kernel_comunicaciones.h"
#include "kernel_peticiones.h"
#include "kernel_memoria.h"

void conectar_a_kernel_memory();
void iniciar_configuracion(char* path);
void iniciar_logger();
void iniciar_planificador();
void ejecutar_servidor_kernel();
void *atender_cliente_scheduler(void* arg);

void enviar_pid_cpu(int socket_cpu, int pid);
//void enviar_io_sleep(int socket_io, int pid, int tiempo_bloqueo);
void enviar_contexto_a_cpu(t_pcb* pcb, int socket_cpu);

void destruir_interfaz_io(void* elemento);
void terminar_kernel();

//MUTEX
void iniciar_lista_mutexes(void);



#endif

