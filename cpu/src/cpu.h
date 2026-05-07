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
#include "instrucciones.h"
#include "cpu_conexiones.h"
#include "cpu_ciclo_de_instruccion.h"
#include "cpu_utils.h"
#include "cpu_procesos.h"


extern t_log* logger;

// Función principal del CPU
//void iniciar_io(char* path_config);
void conectar_a_scheduler(int id_cpu, t_config* config);

void conectar_a_kernel_memory(int id_cpu, t_config* config);

void conectar_a_memory_stick(int id_cpu, t_config* config);

void devolver_contexto_a_kernel(t_contexto* ctx, int motivo_devolucion);


#endif