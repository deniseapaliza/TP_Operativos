#include "swap.h"

t_log* logger; 
t_config* config;
int fd_kernel_memory; 


int main(int argc, char* argv[]) {

	  if (argc < 2) {
        printf("Uso: %s [CONFIG]\n", argv[0]);
        return EXIT_FAILURE; 
    }

    //DEL CONFIG SE SACAN LOS VALORES DE IP_ESCUCHA Y PUERTOS_ESCUCHA
    //Creacion del config
    config = config_create(argv[1]);
    if(config == NULL){
        printf("Error al cargar config\n");
        return EXIT_FAILURE;
    }
    // Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("swap.log", "SWAP", 1, log_level);

	//CLIENTE -> MEMORY
	conectar_a_kernel_memory();

    // Crear proceso inicial (PID 0)
    log_info(logger, "SWAP lista para recibir procesos");
/*
	char* ip_escucha = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
	
	//INICIO EL KERNEL SCHEDULER COMO SERVIDOR
	
	int server = iniciar_servidor(ip_escucha, puerto_escucha);   

	log_info(logger, "Kernel Scheduler listo para recibir conexiones");

	/*Logger
	logger = log_create("swap.log", "SWAP", 1, LOG_LEVEL_INFO);
	
	//config
	config = config_create("src/swap.config"); // cambio de config del io, permitio no imprimir segmentation fault en la terminal 
	if(config == NULL) {
        log_error(logger, "Error: no se encontró swap.config");
        log_destroy(logger);
        return EXIT_FAILURE;
	}
	//Conexion a kernel memory
	conectar_a_kernel_memory(config);
*/
    while(1) {
       sleep(1);
    }

	close(fd_kernel_memory);
    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return 0;
}

void conectar_a_kernel_memory(){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE SWAP AL SERVIDOR
	t_modulo mi_identidad = MOD_SWAP;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_handshake
    log_info(logger, "Conectado a kernel memory");

}
