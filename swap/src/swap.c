#include "swap.h"

t_log* logger; 
t_config* config;

int main(int argc, char* argv[]) {
	char* ip; 
	char* puerto;
	//Logger
	logger = log_create("swap.log", "SWAP", 1, LOG_LEVEL_INFO);
	
	//config
	config = config_create("src/swap.config"); 
	if(config == NULL) {
        log_error(logger, "Error: no se encontró swap.config");
        log_destroy(logger);
        return EXIT_FAILURE;
	}

	ip = config_get_string_value(config, "IP_MEMORY");
	puerto = config_get_string_value(config, "PUERTO_MEMORY");

	//ME CONECTO CON EL SERVIDOR
	int fd_memory = crear_conexion(ip, puerto);
	if(fd_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		return EXIT_FAILURE;
	}

	//LE DECIMOS QUE SOMOS EL CIENTE SWAP AL SERVIDOR
	t_modulo mi_identidad = MOD_SWAP;

	send(fd_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    log_info(logger, "Handshake enviado al Memory!");
	printf("SWAP conectado");


	//SE QUEDA ESPERANDO ORDENES
    while(1) {
        int cod_op = recibir_operacion(fd_memory);
        if(cod_op == -1) break; // Se desconectó
    }
	
	close(fd_memory);

    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return 0;
}

