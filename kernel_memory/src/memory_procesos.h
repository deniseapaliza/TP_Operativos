#ifndef PROCESOS_H
#define PROCESOS_H

#include <commons/collections/list.h>


// ================== FUNCIONES ==================


typedef struct {
    int pid;
    char** instrucciones;
    int cantidad_instrucciones;
    t_contexto contexto;
} t_proceso_memoria;


t_proceso_memoria* buscar_proceso(int pid);
void iniciar_proceso(int pid, char* path_relativo);
char* obtener_instruccion(int pid, int pc);

#endif