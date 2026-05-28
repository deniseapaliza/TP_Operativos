#include "cpu.h"

extern t_log* logger; // <--- Esto le dice: "Buscá el logger que está en cpu.c"
extern int fd_scheduler;    // Hacé lo mismo con los fds si no los tenés
extern int fd_kernel_memory;
extern int fd_memory_stick;

int main(int argc, char* argv[]) {
    // Validación de argumentos
    if (argc < 3 ) {
        printf("Uso: %s [CONFIG] [ID_CPU]\n", argv[0]);
        return EXIT_FAILURE;
    }
 
    int id_cpu = atoi(argv[2]);

    t_config* config = config_create(argv[1]);
	if(config == NULL){
    	printf("Error al cargar config\n");
    	return EXIT_FAILURE;
	}

 
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);
    logger = log_create("cpu.log", "CPU", 1, log_level);


    //por las dudas
    if(logger == NULL) {
        printf("Error al crear el logger\n");
        return EXIT_FAILURE;
    }


	//CONEXIONES
    conectar_a_kernel_memory(id_cpu, config); //aca adetro vemos d e reicbir lista de sticks
	
    //conectar_a_memory_stick(id_cpu, config); //aca nos conectamos con cada stick
    conectar_a_scheduler(id_cpu, config);
	
    log_info(logger, "CPU %d lista para recibir procesos", id_cpu);

    procesar(logger);
    
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;

}


