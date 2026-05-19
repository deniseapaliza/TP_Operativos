#include "kernel_utils.h"


t_log* logger;
t_config* config;

extern int fd_cpu;
extern int fd_kernel_memory;

t_queue* cola_new;
t_queue* cola_ready;
t_queue* cola_exit;
t_queue* cola_block;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_cola_exit;
pthread_mutex_t mutex_cola_block;
pthread_mutex_t mutex_lista_io;

sem_t sem_procesos_new;
sem_t sem_procesos_ready;
sem_t sem_cpu_libre;


t_list* lista_interfaces_io;
t_list* lista_procesos_global;
pthread_mutex_t mutex_lista_global;

