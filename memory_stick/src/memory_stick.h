#ifndef MEMORY_STICK_H
#define MEMORY_STICK_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#include <commons/log.h>
#include <commons/config.h>

#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/conexiones/conexiones.c" //cambie la ruta relativa por la normal porque sino no me corre
#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/protocolos/protocolo.h"

extern t_log* logger;

void conectar_a_kernel_memory(t_config* config);
void iterator (char* value);
void* atender_cliente(void* arg);

#endif