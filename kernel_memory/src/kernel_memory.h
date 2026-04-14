#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include <pthread.h>
#include <commons/log.h>

#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/conexiones/conexiones.h" //cambie la ruta relativa por la normal porque sino no me corre
#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/protocolos/protocolo.h"

extern t_log* logger;

void* atender_cliente(void* arg);
void iterator (char* value);

#endif