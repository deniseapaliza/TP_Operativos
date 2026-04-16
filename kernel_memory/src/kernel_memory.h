#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>
#include <commons/config.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

extern t_log* logger;

void* atender_cliente(void* arg);
void iterator (char* value);

#endif