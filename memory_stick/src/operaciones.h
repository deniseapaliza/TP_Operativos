#ifndef OPERACIONES_H
#define OPERACIONES_H

#include <string.h>
#include <unistd.h>

#include "memory_stick.h"
#include "utils/protocolos/protocolo.h"

extern t_log* logger;
extern void* memoria;
extern int tamanio_memoria;
extern int memory_delay;

void atender_operaciones(int socket);

#endif