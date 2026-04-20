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
 
    int id_cpu = atoi(argv[2]);

	config = config_create(argv[1]);
	if(config == NULL){
    	printf("Error al cargar config\n");
    	return EXIT_FAILURE;
	}
	
	//Logger
	//logger = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    //Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("cpu.log", "CPU", 1, log_level);

	//CONEXIONES
    conectar_a_kernel_memory(id_cpu);
	conectar_a_scheduler(id_cpu);
	conectar_a_memory_stick(id_cpu);

	log_info(logger, "CPU %d lista para recibir procesos", id_cpu);

    while(1) {
    // esperar que el scheduler mande un proceso
    t_contexto ctx;
    if(recv(fd_scheduler, &ctx, sizeof(t_contexto), MSG_WAITALL) <= 0){
        log_error(logger, "Se desconectó el Kernel Scheduler");
        break;
    }

    log_info(logger, "## PID: %d - FETCH - Program Counter: %d", ctx.pid, ctx.PC);

    // ACA DESPUES VA A IR EL CICLO FETCH -> DECODE -> EXECUTE
    // por ahora solo loggeamos que recibimos el proceso
    log_info(logger, "## PID: %d - Proceso recibido, PC: %d", ctx.pid, ctx.PC);
}

    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}


void conectar_a_scheduler(int id_cpu){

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

void conectar_a_kernel_memory(int id_cpu){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0);//Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    send(fd_kernel_memory, &id_cpu, sizeof(int), 0);
	log_info(logger, "CPU %d conectada al Kernel Memory", id_cpu);

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_kernel_memory);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	//close(fd_kernel_memory);
}

void conectar_a_memory_stick(int id_cpu){
	char *ip = config_get_string_value(config, "IP_MEMORY_STICK");
	char *puerto = config_get_string_value(config, "PUERTO_MEMORY_STICK");

	fd_memory_stick = crear_conexion(ip, puerto);
	if(fd_memory_stick == -1){
		log_error(logger, "Error al conectar con Memory Stick");
		return;
	}
	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

    send(fd_memory_stick, &mi_identidad, sizeof(int), 0);
    send(fd_memory_stick, &id_cpu, sizeof(int), 0); // 🔴 consistente

    log_info(logger, "CPU %d conectada a Memory Stick", id_cpu);

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_memory_stick);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	//close(fd_memory_stick);
}