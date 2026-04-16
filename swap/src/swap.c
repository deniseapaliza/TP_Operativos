#include "swap.h"

t_log* logger; 
t_config* config;

int main(int argc, char* argv[]) {
    
	char* ip; 
	char* puerto;
	//Logger
	logger = log_create("io.log", "IO", 1, LOG_LEVEL_INFO);
	
	//config
	config = config_create("src/swap.config"); // cambio de config del io, permitio no imprimir segmentation fault en la terminal 
	if(config == NULL) {
        log_error(logger, "Error: no se encontró swap.config");
        log_destroy(logger);
        return EXIT_FAILURE;
	}

	ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	//ME CONECTO CON EL SERVIDOR
	int fd_scheduler = crear_conexion(ip, puerto);
	printf("FD = %d\n", fd_scheduler);
	if(fd_scheduler == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		return EXIT_FAILURE;
	}

	//LE DECIMOS QUE SOMOS EL CIENTE IO AL SERVIDOR
	t_modulo mi_identidad = MOD_SWAP;

	send(fd_scheduler, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    log_info(logger, "Handshake enviado al Kernel Memory!");
	printf("SWAP conectado");


	//SE QUEDA ESPERANDO ORDENES
    while(1) {
        int cod_op = recibir_operacion(fd_kernel_memory);
        if(cod_op == -1) break; // Se desconectó
    }
	
	close(fd_kernel_memory);

    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return 0;
}

