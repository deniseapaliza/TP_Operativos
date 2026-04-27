#include "kernel_memory.h"


t_log* logger;
t_config* config;
t_list* lista_sticks_disponibles;
t_list* procesos;

pthread_mutex_t mutex_procesos;
pthread_mutex_t mutex_sticks;

int main(int argc, char* argv[]) {
    // Validación TP
    if (argc < 2) {
        printf("Uso: %s [CONFIG]\n", argv[0]);
        return EXIT_FAILURE;
    }
    //Creacion config
    config = config_create(argv[1]);
    if(config == NULL){
        printf("Error: no se pudo cargar el config\n");
        return EXIT_FAILURE;
    }
    // Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("memory.log", "MEMORY", 1, log_level);

	char* ip_escucha = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
	
    lista_sticks_disponibles = list_create();
    procesos = list_create();

    pthread_mutex_init(&mutex_procesos, NULL);
    pthread_mutex_init(&mutex_sticks,   NULL);

	//INICIO EL KERNEL MEMORY COMO SERVIDOR
	int server = iniciar_servidor(ip_escucha, puerto_escucha);
    if(server == -1){
        log_error(logger, "No se pudo iniciar el servidor");
        return EXIT_FAILURE;
    }   

	log_info(logger, "Kernel Memory listo para recibir conexiones");

	while(1){
		int cliente = esperar_cliente(server);
	
        if(cliente == -1){
            log_error(logger, "Error al aceptar cliente");
            break;
        }

		log_info(logger, "Se conectó un cliente");

        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = cliente;

        pthread_t hilo;
        pthread_create(&hilo, NULL, atender_cliente, socket_cliente);
        pthread_detach(hilo);
	}
    pthread_mutex_destroy(&mutex_procesos);
    pthread_mutex_destroy(&mutex_sticks);
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}
