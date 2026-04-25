#include "cpu.h"
#include "cpu_ciclo_de_instruccion.c"
#include "cpu_procesos.c"
#include "cpu_conexiones.c"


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

    t_log* logger = log_create("cpu.log", "CPU", 1, log_level);

	//CONEXIONES
    conectar_a_kernel_memory(id_cpu, config);
	conectar_a_scheduler(id_cpu, config);
	conectar_a_memory_stick(id_cpu, config);

	log_info(logger, "CPU %d lista para recibir procesos", id_cpu);

    procesar(logger);
    
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;

}


