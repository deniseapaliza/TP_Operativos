#ifndef KERNEL_IO_H
#define KERNEL_IO_H
 
#include <stdint.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/collections/queue.h>
 
#include "kernel_pcb.h"
//#include "kernel_scheduler.h"   // t_io_interfaz, lista_interfaces_io, mutex_lista_io
#include "kernel_planificacion.h" // pasar_a_exit, pasar_a_ready, sem_cpu_libre, etc.
#include "utils/protocolos/protocolo.h"
#include "utils/conexiones/conexiones.h"
 
extern t_log*    logger;
extern t_config* config;
extern int       fd_kernel_memory;
 
extern t_list*          lista_interfaces_io;
extern pthread_mutex_t  mutex_lista_io;
 
extern t_queue*         cola_ready;
extern pthread_mutex_t  mutex_cola_ready;
extern sem_t            sem_procesos_ready;
extern sem_t            sem_cpu_libre;

// ─── Handlers de syscall (llamados desde el switch en atender_cliente_scheduler) ───
 
void handle_io_sleep (int socket);
void handle_io_stdin (int socket);
void handle_io_stdout(int socket);
void handle_io_fin   (int socket, t_io_interfaz* io_conectada);
 
// ─── Envío de peticiones a los módulos IO ───────────────────────────────────────
 
void enviar_io_sleep (int socket_io, int pid, int tiempo_ms);
void enviar_io_stdin (int socket_io, int pid, int tamanio);
void enviar_io_stdout(int socket_io, int pid, void* buffer, int tamanio);
 
// ─── Comunicación con Kernel Memory (intermediario) ─────────────────────────────
 
void* solicitar_lectura_kernel_memory (int pid, uint32_t dir_logica, int tamanio);
void  solicitar_escritura_kernel_memory(int pid, uint32_t dir_logica, void* datos, int tamanio);
 
// ─── Helpers internos ────────────────────────────────────────────────────────────
 
t_io_interfaz* buscar_interfaz_por_nombre(char* nombre);
void           despachar_siguiente_en_io (t_io_interfaz* io);
 
#endif