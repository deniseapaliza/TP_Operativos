#ifndef MEMORY_SEGMENTACION_H
#define MEMORY_SEGMENTACION_H

#include "memory_utils.h"
#include "memory_procesos.h"

/* ================================================================
 * NUEVO (check 3): representación de un segmento en la tabla
 * base    = dirección física global donde arranca el segmento
 * limite  = tamaño en bytes del segmento
 * ================================================================ */
typedef struct {
    int id_segmento;
    int base;     
    int limite;
} t_segmento;
/* ================================================================
 * NUEVO (check 3): hueco libre en el espacio de usuario
 * Se usa para Best Fit / Worst Fit y para compactación.
 * ================================================================ */
typedef struct {
    int base;
    int tamanio;
} t_hueco;




/* Asigna un segmento al proceso indicado dentro del hueco elegido.
 * Retorna 0 si OK, -1 si no hay hueco, -2 si hay espacio total pero
 * no contiguo (hay que compactar). */
int crear_segmento(int pid, int id_seg, int tamanio);
 
/* Libera el segmento id_seg del proceso pid y fusiona huecos adyacentes. */
int eliminar_segmento(int pid, int id_seg);

/* Busca un segmento por id dentro de la tabla de un proceso.*/
t_segmento* buscar_segmento(t_proceso_memoria* p, int id_seg);

/* Compactación: mueve todos los segmentos al inicio de la memoria y
 * reconstruye la lista de huecos con un único hueco al final. */
void compactar_memoria(void);

void agregar_hueco(int base, int tamanio);
 
/* Ordena huecos_libres por base y fusiona los adyacentes. */
void fusionar_huecos_adyacentes(void);
 
/* Algoritmos de selección. Devuelven el hueco sin quitarlo de la lista. */
t_hueco* buscar_best_fit(int tamanio);
t_hueco* buscar_worst_fit(int tamanio);
 
/* Llama a best o worst según ALLOCATION_STRATEGY del config. */
t_hueco* seleccionar_hueco(int tamanio);

int traducir_dir_logica(int pid, int dir_logica, int tamanio, int* dir_fisica_out);


#endif