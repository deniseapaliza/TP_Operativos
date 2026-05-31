#ifndef MEMORY_STICK_CONEXIONES_H
#define MEMORY_STICK_CONEXIONES_H


#include "memory_stick_utils.h"

#include "memory_stick.h"

void conectar_a_kernel_memory();
void iniciar_servidor_memory_stick();
void* atender_cliente(void* arg);

#endif
