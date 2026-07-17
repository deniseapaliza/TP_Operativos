#include "memory_inicializador.h"

void iniciar_logger_memory() {
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("kernel_memory.log", "MEMORY", 1, log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear logger\n");
        exit(EXIT_FAILURE);
    }
}

void iniciar_configuracion_memory(char* path) {
    config = config_create(path);
    if (config == NULL) {
        fprintf(stderr, "Error al leer config: %s\n", path);
        exit(EXIT_FAILURE);
    }
}

void ejecutar_servidor_memory() {
    char* puerto = config_get_string_value(config, "PUERTO_ESCUCHA");
    int server_fd = iniciar_servidor(NULL, puerto); // NULL para escuchar en cualquier IP

    if (server_fd == -1) {
        log_error(logger, "Fallo al iniciar servidor en puerto %s.", puerto);
        exit(EXIT_FAILURE);
    }

    log_info(logger, "Kernel Memory escuchando en puerto %s", puerto);

    while (1) {
        int socket_cliente = esperar_cliente(server_fd);
        if (socket_cliente != -1) {
            pthread_t hilo;
            //pasar el socket por referencia dinámica para evitar race conditions
            int* socket_ptr = malloc(sizeof(int));
            *socket_ptr = socket_cliente;
            
            pthread_create(&hilo, NULL, atender_cliente, socket_ptr);
            pthread_detach(hilo);
        }
    }
}


void iniciar_estructuras_memoria() {
    //int tamanio_memoria = config_get_int_value(config, "SEGMENT_MAX_SIZE"); 

    //espacio_usuario = malloc(tamanio_memoria);
    //memset(espacio_usuario, 0, tamanio_memoria);

    procesos = list_create();
    lista_sticks_disponibles = list_create();
    huecos_libres = list_create(); 
    procesos_swapeados = list_create();

    pthread_mutex_init(&mutex_procesos, NULL);
    pthread_mutex_init(&mutex_sticks, NULL);
    pthread_mutex_init(&mutex_huecos, NULL);
    pthread_mutex_init(&mutex_fd_ks, NULL);
    pthread_mutex_init(&mutex_swap, NULL);
    pthread_mutex_init(&mutex_fd_swap, NULL);

    log_info(logger, "Memoria principal inicializada");
}


void terminar_memory() {
    pthread_mutex_destroy(&mutex_procesos);
    pthread_mutex_destroy(&mutex_sticks);
    pthread_mutex_destroy(&mutex_huecos);
    pthread_mutex_destroy(&mutex_fd_ks);
    pthread_mutex_destroy(&mutex_swap);
    pthread_mutex_destroy(&mutex_fd_swap);
    log_destroy(logger);
    config_destroy(config);

    list_destroy_and_destroy_elements(procesos, destruir_proceso_memoria);
    list_destroy_and_destroy_elements(lista_sticks_disponibles, destruir_info_stick);
    
    list_destroy_and_destroy_elements(huecos_libres, free);
    //free(espacio_usuario);
}


void destruir_info_stick(void* elemento) {
    t_info_stick* info = (t_info_stick*) elemento;
    if (info->ip) free(info->ip);
    if (info->puerto) free(info->puerto);
    free(info);
}


void destruir_proceso_memoria(void* elemento) {
    t_proceso_memoria* p = (t_proceso_memoria*) elemento;
    if (p->instrucciones) {
        for (int i = 0; i < p->cantidad_instrucciones; i++) {
            free(p->instrucciones[i]);
        }
        free(p->instrucciones);
    }
    if (p->contexto.tabla_de_segmentos) {
        list_destroy_and_destroy_elements(p->contexto.tabla_de_segmentos, free);
    }
    free(p);
}


