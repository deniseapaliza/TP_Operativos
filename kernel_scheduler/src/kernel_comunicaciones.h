#ifndef KERNEL_COMUNICACIONES_H
#define KERNEL_COMUNICACIONES_H

#include "kernel_peticiones.h"
#include "kernel_pcb.h"
#include "kernel_utils.h"
#include "kernel_cpu.h"
#include "kernel_planificacion.h"

void registrar_socket_interrupciones(int id_cpu, int socket);
void registrar_socket_procesos(int id_cpu, int socket);

void conectar_a_kernel_memory();

void enviar_pid_cpu(int socket_cpu, int pid);

void enviar_contexto_a_cpu(t_pcb* pcb, int socket_cpu);

void despachar_proceso(t_pcb* pcb, int fd_cpu);

void* atender_cliente_scheduler(void* arg);

t_io_interfaz* registrar_cliente_scheduler(int socket, int modulo);
	
void destruir_interfaz_io(void* elemento);

void* hilo_escuchar_memoria(void* arg);

void ver_de_des_suspender_procesos();


#endif

