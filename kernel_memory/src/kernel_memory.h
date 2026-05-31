#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H


#include "memory_utils.h"
#include "memory_inicializador.h"





extern t_log* logger;
extern t_config* config;
extern t_list* lista_sticks_disponibles;
extern t_list* procesos;


extern pthread_mutex_t mutex_procesos;
extern pthread_mutex_t mutex_sticks;
extern pthread_mutex_t mutex_huecos;   /* NUEVO (check 3): protege huecos_libres */



/* Funciones */
void iniciar_configuracion_memory(char* path);   
void iniciar_logger_memory();                   
void iniciar_estructuras_memoria();
void ejecutar_servidor_memory();                
void terminar_memory();

#endif



