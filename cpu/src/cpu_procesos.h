#ifndef CPU_PROCESOS_H
#define CPU_PROCESOS_H


#include "instrucciones.h"
#include "cpu_ciclo_de_instruccion.h"
#include "cpu_utils.h"
#include "cpu_conexiones.h"


extern int fd_scheduler;
extern int fd_kernel_memory;
extern t_log* logger;

void procesar(t_log* logger);

#endif


