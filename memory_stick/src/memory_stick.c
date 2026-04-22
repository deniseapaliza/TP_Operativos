#include "memory_stick.h"

t_log* logger;
t_config* config;
int fd_kernel_memory;

void* memoria;
int tamanio_memoria;
int memory_delay;

void* atender_cliente(void* arg)
{
    int socket = *(int*) arg;
    free(arg);

    int modulo;

    if(recv(socket, &modulo, sizeof(int), MSG_WAITALL) <= 0){
        log_error(logger, "Error en handshake");
        close(socket);
        return NULL;
    }

    if(modulo == MOD_CPU){
        int id_cpu;

        if(recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0){
            log_error(logger, "Error al recibir ID CPU");
            close(socket);
            return NULL;
        }
        log_info(logger, "## CPU %d Conectada", id_cpu);
    } else {
        close(socket);
        log_warning(logger, "Modulo desconocido");
    }

    /*// FUTURO: pedidos CPU → Memory
    while(1){
        int cod_op = recibir_operacion(socket);

        if(cod_op == -1){
            log_warning(logger, "CPU desconectada");
            break;
        }

        // acá después vas a reenviar a memory
    }*/
	
	//ATIENDO PETICIONES
	/*while (1) {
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
                
                list_iterate(lista, (void*) iterator);
                list_destroy_and_destroy_elements(lista, free);                
                break;
                
            default:
                log_warning(logger, "Operacion desconocida.");
                break;
        }
    }*/
    atender_operaciones(socket);

    close(socket);
    return NULL;
}

int main(int argc, char* argv[]) {
    // Validación TP
    if (argc < 3) {
        printf("Uso: %s [CONFIG] [TAMANIO]\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    //config = config_create("/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/memory_stick/src/memory_stick.config"); //Creacion del config
    char* path_config = argv[1];
    //int tamanio_memoria = atoi(argv[2]);

    config = config_create(path_config);
    if(config == NULL){
        printf("Error: no se pudo cargar el config\n");
        return EXIT_FAILURE;
    }

     // Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("memory_stick.log", "MEMORY_STICK", 1, log_level);

    tamanio_memoria = atoi(argv[2]);
    memoria = malloc(tamanio_memoria);

    memory_delay = config_get_int_value(config, "MEMORY_DELAY");

    log_info(logger, "Memoria reservada: %d bytes", tamanio_memoria);

	//CLIENTE -> MEMORY
	conectar_a_kernel_memory(config, tamanio_memoria);
	
	//INICIO EL MEMORY STICK COMO SERVIDOR
    iniciar_servidor_memory_stick();

    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}

void conectar_a_kernel_memory(t_config* config, int tamanio_memoria){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE MEMORY STICK AL SERVIDOR
	t_modulo mi_identidad = MOD_MEMORY_STICK;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    send(fd_kernel_memory, &tamanio_memoria, sizeof(int), 0);
    
    //para crear varios memory_stick
    char* ip_escucha = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");

    int len_ip = strlen(ip_escucha) + 1;
    int len_puerto = strlen(puerto_escucha) + 1;

    send(fd_kernel_memory, &len_ip, sizeof(int), 0);
    send(fd_kernel_memory, ip_escucha, len_ip, 0);

    send(fd_kernel_memory, &len_puerto, sizeof(int), 0);
    send(fd_kernel_memory, puerto_escucha, len_puerto, 0);

    log_info(logger, "## Conectado a Kernel Memory");
    //log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio_memoria, ip_escucha, puerto_escucha);
    log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio_memoria);
}

void iniciar_servidor_memory_stick(){
	char* ip_escucha = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
	
	int server = iniciar_servidor(ip_escucha, puerto_escucha);   

    if(server == -1){
        log_error(logger, "Error al iniciar servidor");
        return;
    }

	log_info(logger, "Memory Stick listo para recibir conexiones");

	while(1){
		int cliente = esperar_cliente(server);
	
        if(cliente == -1){
            log_error(logger, "Error al aceptar cliente");
            continue;
        }

		log_info(logger, "Se conectó un cliente");

        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = cliente;

        pthread_t hilo;
        pthread_create(&hilo, NULL, atender_cliente, socket_cliente);
        pthread_detach(hilo);
	}
}

