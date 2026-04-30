#ifndef MEMORY_PROCESOS_H
#define MEMORY_PROCESOS_H

#include "kernel_memory.h"
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

typedef struct {
    int pid;
    char** instrucciones;
    int cantidad_instrucciones;
    t_contexto contexto;
} t_proceso_memoria;


/* ---------- prototipos ---------- */
 
/*
 * Busca un proceso por PID dentro de la lista global.
 * IMPORTANTE: siempre debe llamarse con mutex_procesos tomado por el caller.
 */
t_proceso_memoria* buscar_proceso(int pid);
 
/*
 * Lee el archivo de pseudocódigo asociado a pid, crea la estructura
 * t_proceso_memoria y la agrega a la lista global.
 */
void iniciar_proceso(int pid, char* path_relativo);
 
/*
 * Devuelve una copia dinámica (strdup) de la instrucción en la posición pc.
 * Devuelve strdup("EXIT") si el pid o el pc son inválidos.
 * Toma y libera mutex_procesos internamente.
 */
char* obtener_instruccion(int pid, int pc);

#endif