#include "cpu.h"

int main(int argc, char* argv[]) {
    signal(SIGPIPE, SIG_IGN); 
    
    if (argc < 3 ) {
        printf("Uso: %s [CONFIG] [ID_CPU]\n", argv[0]);
        return EXIT_FAILURE;
    }
 
    id_cpu = atoi(argv[2]);

    config = config_create(argv[1]);
	if(config == NULL){
    	printf("Error al cargar config\n");
    	return EXIT_FAILURE;
	}
 
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    char log_filename[64];
    snprintf(log_filename, sizeof(log_filename), "cpu_%d.log", id_cpu);
    logger = log_create(log_filename, "CPU", 1, log_level);

    //por las dudas
    if(logger == NULL) {
        printf("Error al crear el logger\n");
        return EXIT_FAILURE;
    }
	
    lista_de_sticks_conectados = list_create();

    //CONEXIONES
    conectar_a_kernel_memory(); //aca adetro vemos d e reicbir lista de sticks
    
    conectar_a_scheduler();
	
    log_info(logger, "CPU %d lista para recibir procesos", id_cpu);

    procesar();
    
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;

}