#ifndef KERNEL_SCHEDULER_H
#define KERNEL_SCHEDULER_H

#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include <semaphore.h>
#include <pthread.h>

#include <pthread.h>
#include <commons/log.h>
#include <commons/string.h>
#include "kernel_planificacion.h"

#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/conexiones/conexiones.h" //cambie la ruta relativa por la normal porque sino no me corre
#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/protocolos/protocolo.h"
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

typedef struct {
    char* nombre;    
    int socket_cliente;     
    t_queue* cola_espera;   
    pthread_mutex_t mutex_cola; 
    bool ocupado;
} t_io_interfaz;

extern t_list* lista_interfaces_io;
extern pthread_mutex_t mutex_lista_io;
extern t_list* lista_procesos_global;
extern pthread_mutex_t mutex_lista_global;

// --- COLAS DE ESTADOS ---
extern t_queue* cola_new;
extern t_queue* cola_ready;
extern t_queue* cola_exit;

// --- MUTEX PARA PROTEGER LAS COLAS ---
extern pthread_mutex_t mutex_cola_new;
extern pthread_mutex_t mutex_cola_ready;
extern pthread_mutex_t mutex_cola_exit;

// --- SEMÁFOROS DE PLANIFICACIÓN ---
extern sem_t sem_procesos_new;
extern sem_t sem_procesos_ready;
extern sem_t sem_multiprogramacion;
extern sem_t sem_cpu_libre;

// --- ESTRUCTURAS DE I/O ---
extern t_list* lista_interfaces_io;
extern pthread_mutex_t mutex_lista_io;

extern t_log* logger;
extern int fd_kernel_memory; 

void conectar_a_kernel_memory();
void iniciar_configuracion(char* path);
void iniciar_configuracion(char* path);
void iniciar_logger();
void iniciar_planificador();
void ejecutar_servidor_kernel();
void *atender_cliente_scheduler(void* arg);
void enviar_pid_cpu(int socket_cpu, int pid);
void destruir_interfaz_io(void* elemento);
void terminar_kernel();
t_io_interfaz* buscar_interfaz_por_nombre(char* nombre_buscado);
void enviar_io_sleep(int socket_io, int pid, int tiempo_bloqueo);

#endif

