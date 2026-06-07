#ifndef SWAP_H
#define SWAP_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>

// utils
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

typedef struct {
    int id_segmento;
    int tamanio;
    void* contenido;
} t_segmento_swap;

typedef struct {
    int pid;
    t_list* segmentos;
} t_proceso_swap;

extern t_log* logger;
extern t_config* config;
extern int fd_kernel_memory;

extern FILE* swap_file;
extern int   block_size;
extern int   total_bloques;
extern bool* mapa_bloques;   // true = libre
extern t_list* procesos_swap;

/* Conexión */
void conectar_a_kernel_memory(void);

/* Loop principal */
void loop_swap(void);

/* Operaciones */
void manejar_guardar(void);
void manejar_traer(void);

/* Bloques */
int*  asignar_bloques(int cant);
void  liberar_bloques(int* bloques, int cant);
void  escribir_bloque(int num_bloque, void* datos, int tamanio_dato);
void* leer_bloque(int num_bloque, int tamanio_dato);

/* Procesos */
t_proceso_swap* buscar_proceso_swap(int pid);
t_proceso_swap* crear_proceso_swap(int pid);

#endif