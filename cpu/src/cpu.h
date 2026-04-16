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
void conectar_a_scheduler(t_config* config, int id_cpu);

void conectar_a_kernel_memory(t_config* config);

void conectar_a_memory_stick(t_config* config);

#endif