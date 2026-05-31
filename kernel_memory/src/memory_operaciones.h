#ifndef MEMORY_OPERACIONES_H
#define MEMORY_OPERACIONES_H

#include "memory_procesos.h"
#include "memory_utils.h"

typedef struct {
    int id_segmento;
    int tamanio;
    void* contenido;
} t_segmento_swap;

extern pthread_mutex_t mutex_memoria;

/* Dispatcher principal — llamado desde loop_peticiones */
void manejar_operacion(int socket, op_code op);
 
/* Una función por operación */
void op_init(int socket);
void op_fetch(int socket);
void op_enviar_contexto(int socket);
void op_guardar_contexto(int socket);
void op_espacio(int socket);
void op_leer_memoria(int socket);
void op_escribir_memoria(int socket);
void op_enviar_sticks(int socket);
void op_suspender_proceso(int socket);
void op_des_suspender_proceso(int socket_scheduler);
void op_finalizar_proceso(int socket);

void op_mem_alloc(int socket);
void op_mem_free(int socket);
void op_compactar(int socket);

void* leer_de_memory_stick(int base_global, int limite);
void escribir_en_memory_stick(int base_global, void* contenido, int limite);
void enviar_segmento_a_swap(int pid, int id_segmento, void* contenido, int limite);;
#endif
