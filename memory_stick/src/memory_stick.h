#ifndef MEMORY_STICK_H
#define MEMORY_STICK_H

#include <pthread.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

#include "memory_stick_conexiones.h"
#include "operaciones.h"

#include "memory_stick_utils.h"

extern t_log* logger;
extern t_config* config;

extern void* memoria;
extern int tamanio_memoria;
extern int memory_delay;

extern pthread_mutex_t mutex_memoria;

#endif



