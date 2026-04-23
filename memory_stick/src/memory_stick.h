#ifndef MEMORY_STICK_H
#define MEMORY_STICK_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <sys/socket.h>

#include <commons/log.h>
#include <commons/config.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

#include "operaciones.h"

extern void* memoria;
extern int tamanio_memoria;
extern int memory_delay;
extern t_config* config;
extern t_log* logger;
extern int fd_kernel_memory;

void conectar_a_kernel_memory(t_config* config, int tamanio_memoria);
void* atender_cliente(void* arg);
void iniciar_servidor_memory_stick();


#endif