#include "kernel_inicializador.h"



void iniciar_configuracion(char* path) {
    config = config_create(path);
    if (config == NULL) {
        fprintf(stderr, "Error: No se pudo cargar el config\n");
        exit(EXIT_FAILURE);
    }
}

void iniciar_logger() {
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);
    logger = log_create("kernel.log", "KERNEL", 1, log_level);
}


void terminar_kernel() {
    list_destroy(cola_new);
    for(int i = 0; i < cantidad_colas; i++) {
        list_destroy(colas_ready[i]);
    }
    free(colas_ready);

    if (algoritmos_por_cola != NULL) {
        string_array_destroy(algoritmos_por_cola);
    }

    list_destroy(cola_exit);
    list_destroy(cola_susp_ready);
    list_destroy_and_destroy_elements(lista_procesos_global, destruir_pcb);

    pthread_mutex_destroy(&mutex_cola_new);
    pthread_mutex_destroy(&mutex_cola_ready);
    pthread_mutex_destroy(&mutex_cola_exit);
    pthread_mutex_destroy(&mutex_fd_km);

    sem_destroy(&sem_procesos_new);
    sem_destroy(&sem_procesos_ready);
    sem_destroy(&sem_cpu_libre);

    list_destroy_and_destroy_elements(lista_interfaces_io, destruir_interfaz_io);
    pthread_mutex_destroy(&mutex_lista_io);

    config_destroy(config);
    log_destroy(logger);
}
