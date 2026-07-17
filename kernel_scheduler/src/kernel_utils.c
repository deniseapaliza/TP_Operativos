#include "kernel_utils.h"

t_log* logger;
t_config* config;

int fd_kernel_memory;
int fd_cpu;
int fd_notificaciones_memoria;


char** algoritmos_por_cola;

t_list* cola_new;
t_list** colas_ready;
t_list* cola_exit;
t_list* cola_exec;
t_list* cola_block;
t_list* cola_susp_ready;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_cola_exit;
pthread_mutex_t mutex_cola_exec;
pthread_mutex_t mutex_cola_block;
pthread_mutex_t mutex_cola_susp_ready;
pthread_mutex_t mutex_lista_io;
pthread_mutex_t mutex_compactacion;
pthread_mutex_t mutex_fd_km;

sem_t sem_procesos_new;
sem_t sem_procesos_ready;
sem_t sem_cpu_libre;

t_list* lista_interfaces_io;
t_list* lista_procesos_global;
pthread_mutex_t mutex_lista_global;
