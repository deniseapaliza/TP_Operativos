#include "kernel_memory.h"


t_log* logger;
t_config* config;
t_list* lista_sticks_disponibles;
t_list* procesos;

pthread_mutex_t mutex_procesos;
pthread_mutex_t mutex_sticks;

void* espacio_usuario;     
t_list* lista_de_procesos; 
t_log* logger;
t_config* config;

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

void iniciar_estructuras_memoria() {
    int tamanio_memoria = config_get_int_value(config, "TAMANIO_MEMORIA");
    
    espacio_usuario = malloc(tamanio_memoria);
    memset(espacio_usuario, 0, tamanio_memoria);

    lista_de_procesos = list_create();
    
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
            
            pthread_create(&hilo, NULL, (void*)atender_cliente_memory, socket_ptr);
            pthread_detach(hilo);
        }
    }
}

void atender_cliente_memory(int* socket_ptr) {
    int socket = *socket_ptr;
    free(socket_ptr);

    while (1) {
        int cod_op = recibir_operacion(socket);
        switch (cod_op) {
            case INICIAR_ESTRUCTURAS_MEMORIA: // Pedido del Kernel
                atender_creacion_proceso(socket);
                break;
            case FETCH_INSTRUCCION: // Pedido de la CPU
                atender_pedido_instruccion(socket);
                break;
            case -1:
                log_error(logger, "Cliente desconectado de Memoria");
                return;
            default:
                log_warning(logger, "Operación desconocida");
                break;
        }
    }
}

void terminar_memory() {
    log_destroy(logger);
    config_destroy(config);
    list_destroy(lista_de_procesos);
    free(espacio_usuario);
}