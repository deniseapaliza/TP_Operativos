#ifndef MEMORY_STICK_CONEXIONES_H
#define MEMORY_STICK_CONEXIONES_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>

#include <commons/log.h>
#include <commons/config.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

#include "operaciones.h"

extern t_log* logger;
extern t_config* config;
extern int fd_kernel_memory;

void conectar_a_kernel_memory(t_config* config, int tamanio_memoria);
void iniciar_servidor_memory_stick();
void* atender_cliente(void* arg);

#endif
