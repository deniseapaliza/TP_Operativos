#include "cpu.h"

t_log* logger; 
t_config* config;

int fd_scheduler;
int fd_kernel_memory;
t_list *fds_memory_sticks;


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

    // Se queda viva (IMPORTANTE para TP) //Lo tiro gpt, no estoy seguro
    while(1){
        sleep(1);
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
	log_info(logger, "CPU %d conectada al Kernel Scheduler", id_cpu);

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_kernel_memory);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	//close(fd_kernel_memory);
}

void conectar_a_memory_sticks(int id_cpu) {
    
    fds_memory_sticks = list_create(); // Inicializamos la lista global
    
    // Traemos los arrays del config
    char** ips_sticks = config_get_array_value(config, "IP_MEMORY_STICKS");
    char** puertos_sticks = config_get_array_value(config, "PUERTOS_MEMORY_STICKS");

    int i = 0;
    // Iteramos mientras haya elementos en el array
    while(ips_sticks[i] != NULL && puertos_sticks[i] != NULL) {
        
        char* ip = ips_sticks[i];
        char* puerto = puertos_sticks[i];

        // 1. Intentamos conectar
        int fd = crear_conexion(ip, puerto);
        
        if(fd == -1){
            log_error(logger, "Error al conectar con Memory Stick en %s:%s", ip, puerto);
        } else {
            // 2. Si conectó, mandamos el Handshake
            t_modulo mi_identidad = MOD_CPU;
            send(fd, &mi_identidad, sizeof(int), 0);
            send(fd, &id_cpu, sizeof(int), 0); 

            log_info(logger, "CPU %d conectada a Memory Stick (%s:%s)", id_cpu, ip, puerto);

            // 3. Guardamos el socket (file descriptor) en la lista
            int* socket_ptr = malloc(sizeof(int));
            *socket_ptr = fd;
            list_add(fds_memory_sticks, socket_ptr);
        }
        i++;
    }
    string_array_destroy(ips_sticks);
    string_array_destroy(puertos_sticks);
}
