#ifndef MEMORY_STICK_UTILS_H
#define MEMORY_STICK_UTILS_H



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

#include <unistd.h>

#include "memory_stick.h"

extern t_log* logger;
extern void* memoria;
extern int tamanio_memoria;
extern int memory_delay;


extern t_config* config;
extern pthread_mutex_t mutex_memoria;

extern int fd_kernel_memory;






#endif
