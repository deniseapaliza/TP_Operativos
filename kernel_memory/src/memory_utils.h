#ifndef MEMORY_UTILS_H_
#define MEMORY_UTILS_H_



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>


#include <commons/config.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/collections/list.h>


#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"


#include "kernel_memory.h"
#include "memory_handlers.h"
#include "memory_procesos.h"
#include "memory_operaciones.h"



extern t_log* logger;
extern t_config* config;
extern t_list* lista_sticks_disponibles;
extern t_list* procesos;

extern pthread_mutex_t mutex_procesos;
extern pthread_mutex_t mutex_sticks;
extern pthread_mutex_t mutex_huecos; 

extern  void* espacio_usuario;

extern int fd_kernel_scheduler;




#endif 






