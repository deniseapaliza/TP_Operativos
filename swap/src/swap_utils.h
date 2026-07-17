#ifndef SWAP_UTILS_H
#define SWAP_UTILS_H



#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>


#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"



extern int SWAP_FILE_SIZE;
extern int BLOCK_SIZE;
extern char* SWAP_FILE_PATH;

extern t_log* logger;
extern t_config* config;
extern int fd_kernel_memory;

extern FILE *swap_file;

#endif









