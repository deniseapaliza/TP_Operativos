#ifndef KERNEL_SCHEDULER_H
#define KERNEL_SCHEDULER_H

#include <pthread.h>
#include <commons/log.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

extern t_log* logger;

void* atender_cliente(void* arg);

#endif

