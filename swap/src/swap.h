#ifndef SWAP_H
#define SWAP_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#include <commons/log.h>
#include <commons/config.h>

// utils
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

// Función principal del IO
//void iniciar_io(char* path_config);

extern t_log* logger;
extern t_config* config;
extern int fd_kernel_memory;

void conectar_a_kernel_memory();

#endif