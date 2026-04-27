#ifndef MEMORY_OPERACIONES_H
#define MEMORY_OPERACIONES_H

#include "kernel_memory.h"

void manejar_operacion(int socket, op_code op);

void op_init(int socket);
void op_fetch(int socket);
void op_pedir_contexto(int socket);
void op_guardar_contexto(int socket);
void op_espacio(int socket);
void op_memoria(int socket);

#endif