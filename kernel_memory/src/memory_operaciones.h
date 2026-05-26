#ifndef MEMORY_OPERACIONES_H
#define MEMORY_OPERACIONES_H

#include "memory_procesos.h"

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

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

void op_mem_alloc(int socket);
void op_mem_free(int socket);
void op_compactar(int socket);
#endif