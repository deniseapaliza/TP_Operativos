#include "memory_utils.h"

t_log* logger;
t_config* config;

t_list* lista_sticks_disponibles;
t_list* procesos;
t_list* huecos_libres;

int tamanio_bloque_swap;
int tamanio_swap_file;
int cant_bloques_swap_file;


pthread_mutex_t mutex_procesos;
pthread_mutex_t mutex_sticks;
pthread_mutex_t mutex_huecos; 
pthread_mutex_t mutex_fd_ks;

//void* espacio_usuario;

int fd_kernel_scheduler = -1;
int fd_swap = -1;

bool* mapa_bloques_swap = NULL;   // true = ocupado, false = libre
t_list* mapa_swap       = NULL;   // lista de t_proceso_swapeado*

pthread_mutex_t mutex_swap;

//TODO: VERIFICAR
int swap_block_size = 0;
int cantidad_bloques_swap = 0;
int* mapa_bloques_swap = NULL;
pthread_mutex_t mutex_swap;