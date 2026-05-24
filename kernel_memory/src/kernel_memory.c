#include "kernel_memory.h"


t_log* logger;
t_config* config;
t_list* lista_sticks_disponibles;
t_list* procesos;

pthread_mutex_t mutex_procesos;
pthread_mutex_t mutex_sticks;
pthread_mutex_t mutex_huecos; 

void* espacio_usuario;

int fd_kernel_scheduler;

int main(int argc, char* argv[]) {
    // 1. Validaciones iniciales
    if (argc < 2) {
        printf("Uso: %s [CONFIG]\n", argv[0]);
        return EXIT_FAILURE;
    }

    // 2. Inicialización de recursos básicos
    iniciar_configuracion_memory(argv[1]);
    iniciar_logger_memory();

    // 3. Preparación del Espacio de Usuario 
    iniciar_estructuras_memoria();

    // 4. Puesta en marcha del servidor
    ejecutar_servidor_memory();

    // 5. Cleanup
    terminar_memory();
    return EXIT_SUCCESS;
}

void iniciar_configuracion_memory(char* path) {
    config = config_create(path);
    if (config == NULL) {
        fprintf(stderr, "Error al leer config: %s\n", path);
        exit(EXIT_FAILURE);
    }
}
void iniciar_logger_memory() {
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("kernel_memory.log", "MEMORY", 1, log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear logger\n");
        exit(EXIT_FAILURE);
    }
}

void iniciar_estructuras_memoria() {
    int tamanio_memoria = config_get_int_value(config, "SEGMENT_MAX_SIZE"); 

    espacio_usuario = malloc(tamanio_memoria);
    memset(espacio_usuario, 0, tamanio_memoria);

    procesos = list_create();
    lista_sticks_disponibles = list_create();  // faltaba esto
    huecos_libres = list_create(); 

    pthread_mutex_init(&mutex_procesos, NULL);
    pthread_mutex_init(&mutex_sticks, NULL);
    pthread_mutex_init(&mutex_huecos,   NULL);

    log_info(logger, "Memoria principal inicializada con %d bytes", tamanio_memoria);
}

void ejecutar_servidor_memory() {
    char* puerto = config_get_string_value(config, "PUERTO_ESCUCHA");
    int server_fd = iniciar_servidor(NULL, puerto); // NULL para escuchar en cualquier IP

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

void terminar_memory() {
    pthread_mutex_destroy(&mutex_procesos);
    pthread_mutex_destroy(&mutex_sticks);
    pthread_mutex_destroy(&mutex_huecos);
    log_destroy(logger);
    config_destroy(config);
    list_destroy(procesos);
    list_destroy(lista_sticks_disponibles);
    list_destroy_and_destroy_elements(huecos_libres, free);
    free(espacio_usuario);
}