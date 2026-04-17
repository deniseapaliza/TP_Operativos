#ifndef CPU_H
#define CPU_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>
#include <commons/config.h>

// utils
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

extern t_log* logger;

// Función principal del CPU
//void iniciar_io(char* path_config);
void conectar_a_scheduler(int id_cpu);

void conectar_a_kernel_memory(int id_cpu);

void conectar_a_memory_sticks(int id_cpu);

#endif