#ifndef MEMORY_HANDLERS_H
#define MEMORY_HANDLERS_H

#include "kernel_memory.h"
#include "utils/protocolos/protocolo.h"

int recibir_handshake(int socket);
void manejar_handshake(int socket, int modulo);

void manejar_cpu(int socket);
void manejar_memory_stick(int socket);

#endif