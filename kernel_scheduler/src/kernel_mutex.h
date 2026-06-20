#ifndef KERNEL_MUTEX_H
#define KERNEL_MUTEX_H


#include "kernel_planificacion.h"
//#include "utils/protocolos/protocolo.h"
//#include "utils/conexiones/conexiones.h"
#include "kernel_pcb.h"
#include "kernel_utils.h"


typedef struct{
    char*    nombre;
    t_pcb*   duenio;        // NULL si está libre
    t_list* cola_espera;   // procesos bloqueados esperando este mutex
    pthread_mutex_t mutex_interno;
}t_mutex;

typedef struct {
    t_pcb* pcb;
    int socket_cpu; // O el ID de la CPU
} t_proceso_exec;

extern t_list* lista_mutex;
extern pthread_mutex_t mutex_lista_mutex;

void iniciar_lista_mutexes(void);        
//void destruir_mutex_kernel(void* elem);

// Operaciones (llamadas desde el handler de syscalls)
t_mutex* crear_mutex(t_pcb* pcb, char* nombre);           
void mutex_lock(t_pcb* pcb, char* nombre, int socket_cpu);  
void mutex_unlock(t_pcb* pcb, char* nombre, int socket_cpu); 
void aplicar_herencia(t_pcb* duenio);
void aplicar_restauracion(t_pcb* pcb); 
void ejecutar_wait_mutex(t_pcb* proceso_solicitante, t_mutex* mutex);
void ejecutar_signal_mutex(t_mutex* mutex);
void propagar_herencia_prioridad(t_pcb* pcb_bloqueado);

// Helpers
t_mutex* buscar_mutex(char* nombre);                
void liberar_mutex_por_fin_proceso(t_pcb* pcb);

//busqueda
t_pcb* encontrar_proceso_menor_prioridad_en_exec(int prioridad_candidata);
int obtener_prioridad_maxima_bloqueados(t_mutex* mutex);
void verificar_desalojo_por_prioridad(int nueva_prioridad);
int calcular_prioridad_actual_proceso(t_pcb* pcb);
#endif