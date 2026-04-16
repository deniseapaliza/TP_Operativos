#include "cpu.h"

t_log* logger; 
t_config* config;


void conectar_a_kernel_memory(t_config* config);

void conectar_a_memory_stick(t_config* config);

int main(int argc, char* argv[]) {
	//Logger
	logger = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
	
	//config
	config = config_create("src/cpu.config"); 
	if(config == NULL) {
        log_error(logger, "Error: no se encontró cpu.config");
        log_destroy(logger);
        return EXIT_FAILURE;
	}
	
	//CONEXIONES
	

	//ME CONECTO CON EL SERVIDOR
	conectar_a_scheduler(config);

	conectar_a_kernel_memory(config);

	conectar_a_memory_stick(config);

    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return 0;
}


void conectar_a_scheduler(t_config* config){

	char* ip = config_get_string_value(config, "IP_SCHEDULER");
	char* puerto = config_get_string_value(config, "PUERTO_SCHEDULER");
	
	int fd_scheduler = crear_conexion(ip, puerto);
	if(fd_scheduler == -1){
		log_error(logger, "Error al conectar con Kernel Scheduler");
		return EXIT_FAILURE;
	}

	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_scheduler, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    log_info(logger, "Handshake enviado al Scheduler!");
	printf("CPU conectado");

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_scheduler);
        if(cod_op == -1) break; // Se desconectó
    }
	*/
	close(fd_scheduler);
	
}

void conectar_a_kernel_memory(t_config* config){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	int fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		return EXIT_FAILURE;
	}
	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    log_info(logger, "Handshake enviado al Kernel Memory!");
	printf("CPU conectado");
	
	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_kernel_memory);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	close(fd_kernel_memory);
}

void conectar_a_memory_stick(t_config* config){
	char *ip = config_get_string_value(config, "IP_MEMORY_STICK");
	char *puerto = config_get_string_value(config, "PUERTO_MEMORY_STICK");

	int fd_memory_stick = crear_conexion(ip, puerto);
	if(fd_memory_stick == -1){
		log_error(logger, "Error al conectar con Memory Stick");
		return EXIT_FAILURE;
	}
	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_memory_stick, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    log_info(logger, "Handshake enviado al Memory Stick!");
	printf("CPU conectado");

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_memory_stick);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	close(fd_memory_stick);
}
