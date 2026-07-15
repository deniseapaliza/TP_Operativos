#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include <signal.h> 

#include "memory_inicializador.h"
#include "memory_handlers.h"
#include "memory_utils.h"


extern t_log* logger;
extern t_config* config;
extern t_list* lista_sticks_disponibles;
extern t_list* procesos;


extern pthread_mutex_t mutex_procesos;
extern pthread_mutex_t mutex_sticks;
extern pthread_mutex_t mutex_huecos; 


/* Funciones */
void iniciar_configuracion_memory(char* path);   
void iniciar_logger_memory();                   
void iniciar_estructuras_memoria();
void ejecutar_servidor_memory();                
void terminar_memory();

#endif



