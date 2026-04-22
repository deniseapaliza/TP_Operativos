#include "kernel_cpu.h"
#include <commons/collections/list.h>
#include <pthread.h>

t_list* cpus;
pthread_mutex_t mutex_cpus;

//No se si va
/*void iniciar_lista_cpus() {
    cpus = list_create();
    pthread_mutex_init(&mutex_cpus, NULL);
}*/

void agregar_cpu(int socket) {
    t_cpu* cpu = malloc(sizeof(t_cpu));
    cpu->socket = socket;
    cpu->libre = true;
    cpu->proceso_actual = NULL;

    pthread_mutex_lock(&mutex_cpus);
    list_add(cpus, cpu);
    pthread_mutex_unlock(&mutex_cpus);
}

t_cpu* obtener_cpu_libre() {
    pthread_mutex_lock(&mutex_cpus);

    for (int i = 0; i < list_size(cpus); i++) {
        t_cpu* cpu = list_get(cpus, i);
        if (cpu->libre) {
            pthread_mutex_unlock(&mutex_cpus);
            return cpu;
        }
    }

    pthread_mutex_unlock(&mutex_cpus);
    return NULL;
}