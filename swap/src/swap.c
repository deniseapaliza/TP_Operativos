#include "swap.h"


int main(int argc, char* argv[]) {

    signal(SIGPIPE, SIG_IGN); 

	  if (argc < 2) {
        printf("Uso: %s [CONFIG]\n", argv[0]);
        return EXIT_FAILURE; 
    }

    //DEL CONFIG SE SACAN LOS VALORES DE IP_ESCUCHA Y PUERTOS_ESCUCHA
    //Creacion del config
    config = config_create(argv[1]);
    if(config == NULL){
        log_error(logger, "Error al cargar config");
        return EXIT_FAILURE;
    }
    // Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    
    t_log_level log_level = log_level_from_string(log_level_str);
    
    SWAP_FILE_SIZE = config_get_int_value(config, "SWAP_FILE_SIZE");
    BLOCK_SIZE = config_get_int_value(config, "BLOCK_SIZE");
    SWAP_FILE_PATH = config_get_string_value(config, "SWAP_FILE_PATH");

    logger = log_create("swap.log", "SWAP", 1, log_level);
    
	conectar_a_kernel_memory();

    inicializar_swap_file();
   
    log_info(logger, "SWAP lista para recibir procesos");

    atender_al_memory(fd_kernel_memory);

    cleanup();

    return 0;
}




