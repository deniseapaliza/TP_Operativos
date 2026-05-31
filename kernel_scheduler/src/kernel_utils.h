#ifndef KERNEL_UTILS_H
#define KERNEL_UTILS_H
#define cantidad_colas 5

// 1. Librerías estándar de C
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// 2. Hilos y Semáforos (POSIX)
#include <pthread.h>
#include <semaphore.h>

// 3. Librerías Commons de la UTN
#include <commons/config.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>

// 4. Cabeceras propias de la capa compartida (Shared)
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

// =================================================================
// DECLARACIONES GLOBALES (EXTERN)
// =================================================================
extern t_log* logger;
extern t_config* config;           
extern int fd_kernel_memory; 
extern int fd_cpu;

extern t_list* lista_procesos_global;
extern pthread_mutex_t mutex_lista_global;

// --- COLAS DE ESTADOS ---
extern t_list* cola_new;
extern t_list** colas_ready;
extern t_list* cola_exit;
extern t_list* cola_exec;
extern t_list* cola_block;
extern t_list* cola_susp_ready;

extern char** algoritmos_por_cola;


// --- MUTEX PARA PROTEGER LAS COLAS ---
extern pthread_mutex_t mutex_cola_new;
extern pthread_mutex_t mutex_cola_ready;
extern pthread_mutex_t mutex_cola_block;
extern pthread_mutex_t mutex_cola_exit;
extern pthread_mutex_t mutex_cola_exec;
extern pthread_mutex_t mutex_cola_susp_ready;
extern t_list* lista_mutex;
extern pthread_mutex_t mutex_lista_mutex;


// --- SEMÁFOROS DE PLANIFICACIÓN ---
extern sem_t sem_procesos_new;
extern sem_t sem_procesos_ready;
extern sem_t sem_cpu_libre;

// --- ESTRUCTURAS DE I/O ---
extern t_list* lista_interfaces_io;
extern pthread_mutex_t mutex_lista_io;


typedef struct {
    char* nombre;    
    int socket_cliente;     
    t_queue* cola_espera;   
    pthread_mutex_t mutex_cola; 
    bool ocupado;
} t_io_interfaz;


#endif

