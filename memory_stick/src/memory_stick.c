#include "memory_stick.h"



int main(int argc, char* argv[]) {
    // Validación TP
    if (argc < 3) {
        printf("Uso: %s [CONFIG] [TAMANIO]\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    config = config_create(argv[1]);
    if(config == NULL){
        printf("Error: no se pudo cargar el config\n");
        return EXIT_FAILURE;
    }

     // Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    tamanio_memoria = atoi(argv[2]);

    int stick_id = config_get_int_value(config, "STICK_ID");
    char log_filename[64];
    snprintf(log_filename, sizeof(log_filename), "memory_stick_%d_%d.log", stick_id, tamanio_memoria);
    logger = log_create(log_filename, "MEMORY_STICK", 1, log_level);

    memoria = calloc(tamanio_memoria, 1);//inicializa todo a 0
    if(memoria == NULL){
        log_error(logger, "Error reservando memoria");
        return EXIT_FAILURE;
    }

    pthread_mutex_init(&mutex_memoria, NULL);

    memory_delay = config_get_int_value(config, "MEMORY_DELAY");

    log_info(logger, "Memoria reservada: %d bytes", tamanio_memoria);

	//CLIENTE -> MEMORY
	conectar_a_kernel_memory();
	
	//INICIO EL MEMORY STICK COMO SERVIDOR
    iniciar_servidor_memory_stick(); 

    free(memoria);
    pthread_mutex_destroy(&mutex_memoria);
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}


