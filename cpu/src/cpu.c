#include "cpu.h"

t_log* logger; 
t_config* config;

int fd_scheduler;
int fd_kernel_memory;
int fd_memory_stick;


int main(int argc, char* argv[]) {
    // Validación argumentos (TP obligatorio)
    if (argc < 3 ) {
        printf("Uso: %s [CONFIG] [ID_CPU]\n", argv[0]);
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    int id_cpu = atoi(argv[2]);
	//./bin/cpu src/cpu.config 1

	//config
	config = config_create(path_config); 
	if(config == NULL) {
		printf("Error: no se encontró el config\n");
        return EXIT_FAILURE;
	}
	//Logger
	//logger = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    //Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("cpu.log", "CPU", 1, log_level);

	//CONEXIONES
	conectar_a_scheduler(config, id_cpu);
	conectar_a_kernel_memory(config);
	conectar_a_memory_stick(config);

	log_info(logger, "CPU %d lista para recibir procesos", id_cpu);

    // Se queda viva (IMPORTANTE para TP) //Lo tiro gpt, no estoy seguro
    while(1){
        sleep(1);
    }

    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}


void conectar_a_scheduler(t_config* config, int id_cpu){

	char* ip = config_get_string_value(config, "IP_SCHEDULER");
	char* puerto = config_get_string_value(config, "PUERTO_SCHEDULER");
	
	fd_scheduler = crear_conexion(ip, puerto);
	if(fd_scheduler == -1){
		log_error(logger, "Error al conectar con Kernel Scheduler");
		exit(EXIT_FAILURE);
	}

	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_scheduler, &mi_identidad, sizeof(t_modulo), 0);//Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    send(fd_scheduler, &id_cpu, sizeof(int), 0);
	log_info(logger, "CPU %d conectada al Kernel Scheduler", id_cpu);

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_scheduler);
        if(cod_op == -1) break; // Se desconectó
    }
	*/
	//close(fd_scheduler);
	
}

void conectar_a_kernel_memory(t_config* config){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
	log_info(logger, "Conectado a Kernel Memory");
	
	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_kernel_memory);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	//close(fd_kernel_memory);
}

void conectar_a_memory_stick(t_config* config){
	char *ip = config_get_string_value(config, "IP_MEMORY_STICK");
	char *puerto = config_get_string_value(config, "PUERTO_MEMORY_STICK");

	fd_memory_stick = crear_conexion(ip, puerto);
	if(fd_memory_stick == -1){
		log_error(logger, "Error al conectar con Memory Stick");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_memory_stick, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
	log_info(logger, "Conectado a Memory Stick");

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_memory_stick);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	//close(fd_memory_stick);
}
