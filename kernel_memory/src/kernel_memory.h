#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>


#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/string.h>

#include "memory_procesos.h"

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

typedef struct {
    char* ip;
    char* puerto;
} t_info_stick;


extern t_log* logger;
extern t_config* config;
extern t_list* lista_sticks_disponibles;
extern t_list* procesos;

extern pthread_mutex_t mutex_procesos;
extern pthread_mutex_t mutex_sticks;

void* atender_cliente(void* arg);


#endif



