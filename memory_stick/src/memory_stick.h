#ifndef MEMORY_STICK_H
#define MEMORY_STICK_H


#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"
#include "memory_stick_conexiones.h"
#include "memory_stick_servidor.h"



extern t_log* logger;

void conectar_a_kernel_memory(int tamanio_memoria);
void* atender_cliente(void* arg);
void iterator (char* value);

#endif



