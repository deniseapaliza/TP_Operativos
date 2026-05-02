#ifndef KERNEL_MUTEX_H
#define KERNEL_MUTEX_H

#include <commons/collections/list.h>
#include <commons/collections/queue.h>
#include <pthread.h>
#include <stdbool.h>
#include <commons/log.h>
#include <stdlib.h>

#include "kernel_planificacion.h"
//#include "utils/protocolos/protocolo.h"
//#include "utils/conexiones/conexiones.h"
#include "kernel_pcb.h"


typedef struct{
    char*    nombre;
    t_pcb*   duenio;        // NULL si está libre
    t_queue* cola_espera;   // procesos bloqueados esperando este mutex
    pthread_mutex_t mutex_interno;
}t_mutex;

extern t_list* lista_mutex;
extern pthread_mutex_t mutex_lista_mutex;

void iniciar_lista_mutexes(void);        
//void destruir_mutex_kernel(void* elem);

// Operaciones (llamadas desde el handler de syscalls)
t_mutex* crear_mutex(t_pcb* pcb, char* nombre);           
void mutex_lock(t_pcb* pcb, char* nombre, int socket_cpu);  
void mutex_unlock(t_pcb* pcb, char* nombre, int socket_cpu);  

// Helpers
t_mutex* buscar_mutex(char* nombre);                
void liberar_mutex_por_fin_proceso(t_pcb* pcb);
#endif