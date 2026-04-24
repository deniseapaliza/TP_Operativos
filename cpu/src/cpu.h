#ifndef CPU_H
#define CPU_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>

// utils
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

typedef struct {
    int pid;
    int pc;
} t_fetch_req;

extern t_log* logger;

// Función principal del CPU
//void iniciar_io(char* path_config);
void conectar_a_scheduler(int id_cpu);

void conectar_a_kernel_memory(int id_cpu);

void conectar_a_memory_stick(int id_cpu);

void devolver_contexto_a_kernel(t_contexto* ctx, int motivo_devolucion);

char* pedir_instruccion_a_memoria(int pid, int pc);

#endif