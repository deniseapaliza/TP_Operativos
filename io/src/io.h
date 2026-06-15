#ifndef IO_H
#define IO_H

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>

// utils
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

// Función principal del IO
//void iniciar_io(char* path_config);
void conectar_a_scheduler();

extern int fd_scheduler;

extern char* tipo_io;

#endif