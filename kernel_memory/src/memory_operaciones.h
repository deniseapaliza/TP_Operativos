#ifndef MEMORY_OPERACIONES_H
#define MEMORY_OPERACIONES_H

#include "memory_utils.h"
#include "memory_procesos.h"
#include "memory_segmentacion.h"
#include "memory_sticks.h"
typedef struct {
    int id_segmento;
    int tamanio;
    void* contenido;
} t_segmento_swap;


typedef struct {
    int pid;
    int id_seg;
    uint32_t old_base;
    uint32_t new_base;
    int size;
    void* data;
} t_mov;

extern pthread_mutex_t mutex_memoria;

int contar_bloques_libres();
int buscar_bloque_libre();
int calcular_bloques_necesarios(int tamanio_segmento);
void* leer_bloque_de_swap(int num_bloque);
void limpiar_info_swap_del_pid(int pid);

/* Dispatcher principal — llamado desde loop_peticiones */
void manejar_operacion(int socket, op_code op);
 
/* Una función por operación */
void op_init(int socket);
void op_fetch(int socket);
void op_enviar_contexto(int socket);
void op_guardar_contexto(int socket);
void op_espacio(int socket);

//DE PROCESOS
void op_suspender_proceso(int socket);
void op_des_suspender_proceso(int socket_scheduler);
void op_finalizar_proceso(int socket);

//DE STICKS
void op_leer_memoria(int socket);
void op_escribir_memoria(int socket);
void op_enviar_sticks(int socket);

//DE MEMORIA
void op_mem_alloc(int socket);
void op_mem_free(int socket);

//DE SWAP
void enviar_segmento_a_swap(int pid, int id_segmento, void* contenido, int limite);
void op_compactar(int socket);
void op_enviar_tabla_segmentos(int socket);


void op_mandar_segment_max_size_a_cpu(int socket);




//Mantener actualizada tabla de contextos
uint32_t traducir_logica_a_fisica_km(t_list* tabla, uint32_t dir_logica);
void op_lectura_logica(int socket);
void op_escritura_logica(int socket);

//Aux
int recibir_pid(int socket);

int obtener_memoria_libre();

#endif
