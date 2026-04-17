#include "io.h"

t_log* logger;
t_config* config;
int fd_scheduler;

int main(int argc, char* argv[]) {
    // Validación argumentos (TP obligatorio)
    if (argc < 2 ) {
        printf("Uso: %s [CONFIG] [TIPO_IO]\n", argv[0]); 
        return EXIT_FAILURE;
    }
    config = config_create(argv[1]);

	char* tipo = argv[2];	//TIPOS ADMISIBLES: SLEEP, STDIN, STDOUT

	

	logger = log_create("io.log", "IO", 1, LOG_LEVEL_INFO);

	//primero conectamos con el kernel scheduler
	conectar_a_scheduler();
	log_info(logger, "IO  lista para recibir procesos");



	// switch(tipo) {
	// 	case "SLEEP" 
	// 		//PETOCIONES
	// 		//kernel haga tal cosa
	// 		break

	// 	case "STDIN"
	// 	//


	// 	case "STDOUT"
		
		
	// }


 	// Se queda viva 
    while(1){
        sleep(1);
    }
	
    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}

void conectar_a_scheduler(){

	char* ip = config_get_string_value(config, "IP_SCHEDULER");
	char* puerto = config_get_string_value(config, "PUERTO_SCHEDULER");
	
	fd_scheduler = crear_conexion(ip, puerto);
	if(fd_scheduler == -1){
		log_error(logger, "Error al conectar con Kernel Scheduler");
		exit(EXIT_FAILURE);
	}
	
	t_modulo mi_identidad = MOD_IO;
	
	send(fd_scheduler, &mi_identidad, sizeof(t_modulo), 0);

	log_info(logger, "IO conectada al Kernel Scheduler");


}

