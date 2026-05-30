#ifndef MEMORY_PROCESOS_H
#define MEMORY_PROCESOS_H

#include "kernel_memory.h"
#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"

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
typedef struct {
    int pid;
    char** instrucciones;
    int cantidad_instrucciones;
    t_contexto contexto;
    t_list* tabla_segmentos;   /* NUEVO (check 3): segmentos activos del proceso */
} t_proceso_memoria;

/* ================================================================
 * NUEVO (check 3): lista global de huecos libres en memoria física
 * Protegida por mutex_huecos (definido en kernel_memory.h / .c).
 * ================================================================ */
extern t_list* huecos_libres;
extern pthread_mutex_t mutex_huecos; 
/* ---------- prototipos ---------- */
 
/*
 * Busca un proceso por PID dentro de la lista global.
 * IMPORTANTE: siempre debe llamarse con mutex_procesos tomado por el caller.
 */
t_proceso_memoria* buscar_proceso(int pid);
 
/*
 * Lee el archivo de pseudocódigo asociado a pid, crea la estructura
 * t_proceso_memoria y la agrega a la lista global.
 */
void iniciar_proceso(int pid, char* path_relativo);

// Finalización
void finalizar_proceso(int pid);
 
/*
 * Devuelve una copia dinámica (strdup) de la instrucción en la posición pc.
 * Devuelve strdup("EXIT") si el pid o el pc son inválidos.
 * Toma y libera mutex_procesos internamente.
 */
char* obtener_instruccion(int pid, int pc);

/* ================================================================
 * NUEVOS (check 3)
 * ================================================================ */
 
/* Agrega un hueco libre al final del espacio lógico cuando se conecta
 * un nuevo Memory Stick de 'tamanio' bytes. */
void agregar_hueco(int base, int tamanio);
 
/* Algoritmos de selección de hueco.
 * Devuelven el hueco elegido SIN quitarlo de la lista (el caller lo
 * recorta o elimina según corresponda). NULL si no hay hueco suficiente. */
t_hueco* buscar_best_fit(int tamanio);
t_hueco* buscar_worst_fit(int tamanio);
 
/* Wrapper que llama a best o worst según ALLOCATION_STRATEGY del config. */
t_hueco* seleccionar_hueco(int tamanio);
 
void fusionar_huecos_adyacentes(void);

/* Asigna un segmento al proceso indicado dentro del hueco elegido.
 * Retorna 0 si OK, -1 si no hay hueco, -2 si hay espacio total pero
 * no contiguo (hay que compactar). */
int crear_segmento(int pid, int id_seg, int tamanio);
 
/* Libera el segmento id_seg del proceso pid y fusiona huecos adyacentes. */
int eliminar_segmento(int pid, int id_seg);
 
/* Compactación: mueve todos los segmentos al inicio de la memoria y
 * reconstruye la lista de huecos con un único hueco al final. */
void compactar_memoria(void);
 
/* Busca un segmento por id dentro de la tabla de un proceso.
 * Siempre llamar con mutex_procesos tomado por el caller. */
t_segmento* buscar_segmento(t_proceso_memoria* p, int id_seg);

// Traducción y acceso físico
int traducir_dir_logica(int pid, int dir_logica, int tamanio, int* dir_fisica_out); //KM traduce para STDIN y STDOUT
t_info_stick* obtener_stick_para_dir(int dir_fisica, int* offset_local_out);


void*   leer_de_stick(t_info_stick* stick, int offset_local, int tamanio);
void    escribir_en_stick(t_info_stick* stick, int offset_local, void* datos, int tamanio);

void*   leer_fisico(int dir_fisica, int tamanio);
void    escribir_fisico(int dir_fisica, void* datos, int tamanio);



#endif