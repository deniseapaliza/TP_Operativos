#ifndef MEMORY_INICIALIZADOR_H_
#define MEMORY_INICIALIZADOR_H_

#include "memory_utils.h"
#include "memory_handlers.h" 
#include "memory_procesos.h"


void destruir_info_stick(void* elemento);
void destruir_proceso_memoria(void* elemento);


void iniciar_logger_memory();
void iniciar_configuracion_memory(char* path);
void ejecutar_servidor_memory();
void iniciar_estructuras_memoria();
void terminar_memory();




#endif 
