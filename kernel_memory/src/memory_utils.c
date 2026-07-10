#include "memory_utils.h"

t_log* logger;
t_config* config;

t_list* lista_sticks_disponibles;
t_list* procesos;
t_list* huecos_libres;

int tamanio_bloque_swap = 0;
int tamanio_swap_file = 0;
int cant_bloques_swap_file=0;


pthread_mutex_t mutex_procesos;
pthread_mutex_t mutex_sticks;
pthread_mutex_t mutex_huecos; 
pthread_mutex_t mutex_fd_ks;
pthread_mutex_t mutex_swap;
pthread_mutex_t mutex_fd_swap;

//void* espacio_usuario;

int fd_kernel_scheduler = -1;
int fd_swap = -1;



//int cantidad_bloques_swap = 0;
//int* mapa_bloques_swap = NULL;

t_list* procesos_swapeados = NULL;  // Lista de t_segmento_suspendido*
t_bitarray* mapa_swap = NULL;       // ← PUNTERO, no valor directo