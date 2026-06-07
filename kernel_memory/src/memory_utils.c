#include "memory_utils.h"

t_log* logger;
t_config* config;

t_list* lista_sticks_disponibles;
t_list* procesos;
t_list* huecos_libres;

pthread_mutex_t mutex_procesos;
pthread_mutex_t mutex_sticks;
pthread_mutex_t mutex_huecos; 
pthread_mutex_t mutex_fd_ks;

//void* espacio_usuario;

int fd_kernel_scheduler = -1;
int fd_swap = -1;
