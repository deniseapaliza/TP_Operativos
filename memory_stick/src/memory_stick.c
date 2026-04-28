#include "memory_stick.h"


t_log* logger;
t_config* config;
int fd_kernel_memory;

void* memoria;
int tamanio_memoria;
int memory_delay;


int main(int argc, char* argv[]) {
    // Validación TP
    if (argc < 3) {
        printf("Uso: %s [CONFIG] [TAMANIO]\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    //config = config_create("/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/memory_stick/src/memory_stick.config"); //Creacion del config
    char* path_config = argv[1];
    //int tamanio_memoria = atoi(argv[2]);

    config = config_create(path_config);
    if(config == NULL){
        printf("Error: no se pudo cargar el config\n");
        return EXIT_FAILURE;
    }

     // Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("memory_stick.log", "MEMORY_STICK", 1, log_level);

    tamanio_memoria = atoi(argv[2]);
    memoria = malloc(tamanio_memoria);

    memory_delay = config_get_int_value(config, "MEMORY_DELAY");

    log_info(logger, "Memoria reservada: %d bytes", tamanio_memoria);

	//CLIENTE -> MEMORY
	conectar_a_kernel_memory(config, tamanio_memoria);
	
	//INICIO EL MEMORY STICK COMO SERVIDOR
    iniciar_servidor_memory_stick();

    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}


