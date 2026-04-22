#include "kernel_planificacion.h"


t_queue* cola_new;
t_queue* cola_ready;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;

sem_t sem_procesos_en_ready;
sem_t sem_cpu_libre;
 
void iniciar_planificador(){
    cola_new = queue_create();
    cola_ready = queue_create();

    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);

    sem_init(&sem_procesos_en_ready, 0, 0);
    sem_init(&sem_cpu_libre, 0, 0);

    log_info(logger, "Planificador inciliazado correctamente.");
}

uint32_t generador_pid = 0;

void iniciar_nuevo_proceso(char* path_instrucciones, uint32_t prioridad){
    t_pcb* nuevo_proceso = malloc(sizeof(t_pcb));

    nuevo_proceso->pid = generador_pid;
    generador_pid++;
    nuevo_proceso->estado = NEW;
    nuevo_proceso->prioridad = prioridad;

    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", nuevo_proceso->pid);

    solicitar_creacion_en_memoria(nuevo_proceso->pid, path_instrucciones);

    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, nuevo_proceso);
    pthread_mutex_unlock(&mutex_cola_new);

    pasar_a_ready();
}

void solicitar_creacion_en_memoria(uint32_t pid, char* path_instrucciones) {
    t_paquete* paquete = crear_paquete(INICIAR_ESTRUCTURAS_MEMORIA);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    int tamanio_path = strlen(path_instrucciones) + 1;
    agregar_a_paquete(paquete, path_instrucciones, tamanio_path);
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);
}

void pasar_a_ready(){
    //sacamoe el proceso de new
    pthread_mutex_lock(&mutex_cola_new);
    if(queue_is_empty(cola_new)){
        pthread_mutex_unlock(&mutex_cola_new);
        return;
    }
    t_pcb* proceso=queue_pop(cola_new);
    pthread_mutex_unlock(&mutex_cola_new);

    //lo metemos en ready
    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(cola_ready, proceso);
    proceso->estado = READY;
    log_info(logger, "## (%d) Pasa del estado NEW al estado READY", proceso->pid);
    pthread_mutex_unlock(&mutex_cola_ready);

    sem_post(&sem_procesos_en_ready);
}