#include "swap.h"

t_log* logger; 
t_config* config;
int fd_kernel_memory; 

void conectar_a_kernel_memory(t_config* config);

int main(int argc, char* argv[]) {

	  if (argc < 2) {
        printf("Uso: %s [CONFIG]\n", argv[0]);
        return EXIT_FAILURE; 
    }
    char* path_config = argv[1]; 


    //DEL CONFIG SE SACAN LOS VALORES DE IP_ESCUCHA Y PUERTOS_ESCUCHA
    //config = config_create("/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/kernel_scheduler/src/kernel_scheduler.config"); //Creacion del config
    config = config_create(path_config);
    if(config == NULL){ //verifico error
        printf("Error: no se pudo cargar el config\n");
        return EXIT_FAILURE;
    }
    // Logger desde config
    //logger = log_create("kernel.log", "KERNEL", 1, LOG_LEVEL_INFO); // HAY QUE SACAR DEL CONFIG
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("swap.log", "SWAP", 1, log_level);

	//CLIENTE -> MEMORY
	conectar_a_kernel_memory(config);

    // Crear proceso inicial (PID 0)
    log_info(logger, "SWAP %d lista para recibir procesos", id_swap);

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
        int cod_op = recibir_operacion(fd_kernel_memory);
        if(cod_op == -1){
			log_warning(logger, "Memory se desconectó");
			break; // Se desconectó
		}
    }

	close(fd_kernel_memory);
    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return 0;
}

void conectar_a_kernel_memory(t_config* config){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		return EXIT_FAILURE;
	}
	//LE DECIMOS QUE SOMOS EL CIENTE SWAP AL SERVIDOR
	t_modulo mi_identidad = MOD_SWAP;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_handshake
    log_info(logger, "Handshake enviado al Kernel Memory!");
	printf("SWAP conectado");

}
