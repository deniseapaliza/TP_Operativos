#ifndef CPU_H
#define CPU_H

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>

// utils
#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/conexiones/conexiones.c" //cambie la ruta relativa por la normal porque sino no me corre
#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/protocolos/protocolo.h"

// Función principal del CPU
//void iniciar_io(char* path_config);
void conectar_a_scheduler(t_config* config);

void conectar_a_kernel_memory(t_config* config);

void conectar_a_memory_stick(t_config* config);

#endif