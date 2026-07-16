#ifndef MEMORY_PROCESOS_H
#define MEMORY_PROCESOS_H


#include "memory_utils.h"
#include "kernel_memory.h"
#include "memory_segmentacion.h"


extern pthread_mutex_t mutex_huecos; 
 
//Busca un proceso por PID dentro de la lista global./
t_proceso_memoria* buscar_proceso(int pid);
 
/*Lee el archivo de pseudocódigo asociado a pid, crea la estructura
t_proceso_memoria y la agrega a la lista global.*/
void iniciar_proceso(int pid, char* path_relativo);

// Finalización
void finalizar_proceso(int pid);
 
/*Devuelve una copia dinámica (strdup) de la instrucción en la posición pc.
 Devuelve strdup("EXIT") si el pid o el pc son inválidos.*/
char* obtener_instruccion(int pid, int pc);


#endif