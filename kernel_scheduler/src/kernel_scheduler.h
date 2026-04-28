#ifndef KERNEL_SCHEDULER_H
#define KERNEL_SCHEDULER_H

#include <pthread.h>
#include <commons/log.h>
#include "kernel_planificacion.h"

//#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/conexiones/conexiones.h" //cambie la ruta relativa por la normal porque sino no me corre
//#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/protocolos/protocolo.h"
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"


extern t_log* logger;
extern int fd_kernel_memory; 

void conectar_a_kernel_memory();
void iniciar_configuracion(char* path);
void iniciar_configuracion(char* path);
void iniciar_logger();
void iniciar_planificador();
void ejecutar_servidor_kernel();
void atender_cliente_scheduler(void* arg); // O el nombre que elijas
void enviar_pid_cpu(int pid);
void terminar_kernel();

#endif

