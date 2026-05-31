#include "memory_utils.h"



t_log* logger;
t_config* config;
t_list* lista_sticks_disponibles;
t_list* procesos;

pthread_mutex_t mutex_procesos;
pthread_mutex_t mutex_sticks;
pthread_mutex_t mutex_huecos; 

void* espacio_usuario;

int fd_kernel_scheduler;
int fd_memory_stick;
int fd_cpu;
int fd_swap;








