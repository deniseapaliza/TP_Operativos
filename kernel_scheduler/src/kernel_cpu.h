#ifndef CPU_H
#define CPU_H

#include "kernel_utils.h"

#include "kernel_pcb.h"

typedef struct {
    int id;
    int socket; //me gustaria cambiarle el nombre a socket_procesos
    int socket_interrupciones;
    bool libre;
    t_pcb* proceso_actual;
} t_cpu;

extern t_list* cpus;
extern pthread_mutex_t mutex_cpus;

//void iniciar_lista_cpus();
void agregar_cpu(int socket);
t_cpu* obtener_cpu_libre();

#endif