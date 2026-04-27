#include "kernel_scheduler.h"

t_log* logger;
t_config* config;

int fd_cpu;


void* atender_cliente(void* arg)
{
    int socket = *(int*) arg;
    free(arg);

	//Recibir handshake
    int modulo;
    if (recv(socket, &modulo, sizeof(int), MSG_WAITALL)<=0){
		log_error(logger, "Error al recibir handshake. Cortando conexión.");
        close(socket);
        return NULL;
	}

	//Loggear
    switch(modulo) {
        case MOD_CPU:
            int id_cpu;

            if(recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0) {
                log_error(logger, "Error al recibir ID CPU");
                close(socket);
                return NULL;
            }

            fd_cpu = socket; // guardamos fd para poder enviarle procesos luego
            log_info(logger, "## CPU %d Conectada", id_cpu);
            //log_info(logger, "## CPU Conectada");                
                                
            // le mandamos el id del proceso a la CPU para que lo ejecute
            enviar_proceso_a_cpu(id_cpu);
                                
            break;
        
        
        case MOD_IO:
            log_info(logger, "## IO Conectado");
            break;

        default:
            log_warning(logger, "Se conectó módulo desconocido");
            break;
    
    }
        
    
	//ATIENDO PETICIONES
	while (1) {
        int cod_op = recibir_operacion(socket);
        
        if (cod_op == -1) {
            log_warning(logger, "El cliente %d se desconectó.", modulo);
            break; // Salimos del while para terminar el hilo
        }
		switch (cod_op) {
            case MENSAJE:
                recibir_mensaje(socket);
                break;
            case PAQUETE:
                t_list* lista = recibir_paquete(socket);
                log_info(logger, "Me llegaron valores en paquete.");
                
                void iterator (char* value){
                    log_info(logger, "%s", value);
                }
                list_iterate(lista, (void*) iterator);
                list_destroy_and_destroy_elements(lista, free);                
                break;
                
            default:
                log_warning(logger, "Operacion desconocida.");
                break;
        }
    }
	close(socket); 
    return NULL;
}

int main(int argc, char* argv[]) {
    //Validación argumentos obligatorios
    if (argc < 2) {
        printf("Uso: %s [CONFIG] [PATH_PROCESO]\n", argv[0]);
        return EXIT_FAILURE; 
    }
    
    //char* path_proceso_inicial = argv[2]; (PREGUNTAR)

    //DEL CONFIG SE SACAN LOS VALORES DE IP_ESCUCHA Y PUERTOS_ESCUCHA
    config = config_create(argv[1]);
    if(config == NULL){ //verifico error
        printf("Error: no se pudo cargar el config\n");
        return EXIT_FAILURE;
    }
    // Logger desde config
    //logger = log_create("kernel.log", "KERNEL", 1, LOG_LEVEL_INFO); // HAY QUE SACAR DEL CONFIG
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("kernel.log", "KERNEL", 1, log_level);

	//CLIENTE -> MEMORY
	conectar_a_kernel_memory();

    // Crear proceso inicial (PID 0)
    log_info(logger, "## (0) Se crea el proceso - Estado: NEW");

	char* ip_escucha = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
	
	//INICIO EL KERNEL SCHEDULER COMO SERVIDOR
	
	int server = iniciar_servidor(ip_escucha, puerto_escucha);   

	log_info(logger, "Kernel Scheduler listo para recibir conexiones");

	while(1){
		int cliente = esperar_cliente(server);
	
        if(cliente == -1){
            log_error(logger, "Error al aceptar cliente");
			break;
        }

		log_info(logger, "Se conectó un cliente");

        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = cliente;

        pthread_t hilo;
        pthread_create(&hilo, NULL, atender_cliente, socket_cliente);
        pthread_detach(hilo);
	}
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}

/*void iterator(char* value) {
	log_info(logger,"%s", value);
}*/

void conectar_a_kernel_memory(){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE SCHEDULER AL SERVIDOR
	t_modulo mi_identidad = MOD_KERNEL;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    log_info(logger, "## Conectado a Kernel Memory");
}


void despachar_proceso(t_pcb* pcb, int fd_cpu) {
    // 1. Cambiamos el estado del PCB administrativo
    pcb->estado = EXEC;
    log_info(logger, "## (%d) Pasa del estado READY al estado EXEC", pcb->pid);

    // 2. Le enviamos SOLAMENTE el PID a la CPU [cite: 257]
    // La CPU, al recibir esto, sabrá que debe pedirle el contexto al KM
    send(fd_cpu, &(pcb->pid), sizeof(int), 0);
}

void enviar_pid_cpu(int pid) {
    send(fd_cpu, &pid, sizeof(int), 0);
    log_info(logger, "## Proceso PID %d enviado a CPU", pid);
}



