#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>
#include <commons/config.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

typedef struct {
    int pid;
    int pc;
} t_fetch_req;

extern t_log* logger;
typedef struct {
    char* ip;
    char* puerto;
} t_info_stick;

void* atender_cliente(void* arg);
void iterator (char* value);

#endif