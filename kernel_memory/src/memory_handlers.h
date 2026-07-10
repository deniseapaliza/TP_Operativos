#ifndef MEMORY_HANDLERS_H
#define MEMORY_HANDLERS_H

#include "memory_utils.h"

#include "memory_procesos.h" 
#include "memory_operaciones.h"

 
/* Devuelve el módulo que se conectó, o -1 si falló la recepción */
int recibir_handshake(int socket);
 
/* Ejecuta el handshake específico según el módulo */
void manejar_handshake(int socket, int modulo);
 
/* Handshakes por módulo */
void manejar_cpu(int socket);
void manejar_kernel_scheduler(int socket); 
void manejar_memory_stick(int socket);
void manejar_swap(int socket);
void manejar_kernel_notificaciones(int socket);

/* Entry point del hilo — arg es int* con el socket */
void* atender_cliente(void* arg);

/* Loop principal de peticiones del cliente ya identificado */
void loop_peticiones(int socket, int modulo);

void manejar_desconexion_stick(int socket);

#endif