#ifndef KERNEL_PETICIONES_H
#define KERNEL_PETICIONES_H

#include "kernel_comunicaciones.h"
#include "kernel_utils.h"
#include "kernel_peticiones.h"

#include "kernel_pcb.h"
#include "kernel_planificacion.h"
#include "kernel_io.h"
#include "kernel_mutex.h"
#include "kernel_memoria.h"

void atender_peticiones(int socket, int modulo, t_io_interfaz* io_conectada);

void rellenar_contexto_desde_paquete(t_contexto* ctx, t_list* datos, int* indice);


#endif

