#ifndef MEMORY_UTILS_H_
#define MEMORY_UTILS_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#include <commons/config.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/collections/list.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

extern int tamanio_bloque_swap;
extern int tamanio_swap_file;
extern int cant_bloques_swap_file;
extern bool* mapa_bloques_swap;
extern t_list* procesos_swapeados;
extern pthread_mutex_t mutex_swap;



typedef struct {
    int id_segmento;
    int limite;
    t_list* bloques_asignados;
} t_segmento_suspendido;


typedef struct {
    char* ip;
    char* puerto;
    int tamanio; 
    int socket; //para poder llevar un registro
    int fd_conexion;  //conexión persistente a Memory Stick
    pthread_mutex_t mutex_fd;  //proteger acceso concurrente
} t_info_stick;

typedef struct {
    int pid;
    char** instrucciones;
    int cantidad_instrucciones;
    t_contexto contexto;
} t_proceso_memoria;


extern t_log* logger;
extern t_config* config;

extern t_list* huecos_libres;
extern t_list* lista_sticks_disponibles;
extern t_list* procesos;

extern pthread_mutex_t mutex_procesos;
extern pthread_mutex_t mutex_sticks;
extern pthread_mutex_t mutex_huecos; 
extern pthread_mutex_t mutex_fd_ks;

//extern void* espacio_usuario;

extern int fd_kernel_scheduler;
extern int fd_swap;

//TODO: VERIFICAR
extern int swap_block_size;
extern int cantidad_bloques_swap;
extern int* mapa_bloques_swap; // Esto va a ser el arreglo de 0s y 1s
extern pthread_mutex_t mutex_swap;

#endif 
