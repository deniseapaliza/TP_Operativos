#ifndef MEMORY_STICK_SERVIDOR_H
#define MEMORY_STICK_SERVIDOR_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#include <commons/log.h>
#include <commons/config.h>

void iniciar_servidor_memory_stick();
void* atender_cliente(void* arg);












