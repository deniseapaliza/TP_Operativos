#ifndef MEMORY_STICK_CONEXIONES_H
#define MEMORY_STICK_CONEXIONES_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#include <commons/log.h>
#include <commons/config.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

void conectar_a_kernel_memory(t_config* config, int tamanio_memoria);


