#include "io.h"

t_log* logger; 
t_config* config;

int main(int argc, char* argv[]) {
    
	char* ip; 
	char* puerto;
	//Logger
	logger = log_create("io.log", "IO", 1, LOG_LEVEL_INFO);
	
	//config
	config = config_create("src/io.config"); // cambio de config del io, permitio no imprimir segmentation fault en la terminal 
	if(config == NULL) {
        log_error(logger, "Error: no se encontró io.config");
        log_destroy(logger);
        return EXIT_FAILURE;
	}

	ip = config_get_string_value(config, "IP_SCHEDULER");
	puerto = config_get_string_value(config, "PUERTO_SCHEDULER");

	//ME CONECTO CON EL SERVIDOR
	int fd_scheduler = crear_conexion(ip, puerto);
	printf("FD = %d\n", fd_scheduler);
	if(fd_scheduler == -1){
		log_error(logger, "Error al conectar con Kernel Scheduler");
		return EXIT_FAILURE;
	}

	//LE DECIMOS QUE SOMOS EL CIENTE IO AL SERVIDOR
	t_modulo mi_identidad = MOD_IO;

	send(fd_scheduler, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    log_info(logger, "Handshake enviado al Scheduler!");
	printf("IO conectado");


	//SE QUEDA ESPERANDO ORDENES
    while(1) {
        int cod_op = recibir_operacion(fd_scheduler);
        if(cod_op == -1) break; // Se desconectó
    }
	
	close(fd_scheduler);

    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return 0;
}
