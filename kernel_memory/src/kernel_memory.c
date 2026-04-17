#include "kernel_memory.h"

t_log* logger;
t_config* config;

void* atender_cliente(void* arg)
{
    int socket = *(int
    *) arg;
    free(arg);

	//Recibir handshake
    int modulo;
    if (recv(socket, &modulo, sizeof(int), MSG_WAITALL)<=0){
		log_error(logger, "Error al recibir handshake. Cortando conexión.");
        close(socket);
        return NULL;
	}

	//Loggear
    switch(modulo){
        case MOD_CPU:
            int id_cpu;

            if(recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0){
                log_error(logger, "Error al recibir ID CPU");
                close(socket);
                return NULL;
            }
            log_info(logger, "## CPU %d Conectada", id_cpu);
            //log_info(logger, "## CPU Conectada");
            break;

        case MOD_KERNEL:
            log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", socket);
            break;
		
		case MOD_MEMORY_STICK:
            int tamanio;
            recv(socket, &tamanio, sizeof(int), MSG_WAITALL);
            log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio);
            break;
		
		case MOD_SWAP:
            log_info(logger, "## SWAP Conectado");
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
    // Validación TP
    if (argc != 2) {
        printf("Uso: %s [CONFIG]\n", argv[0]);
        return EXIT_FAILURE;
    }
    //Creacion config
    //t_config* config = config_create("/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/kernel_memory/src/kernel_memory.config"); //Creacion del config
    char* path_config = argv[1];

    config = config_create(path_config);
    if(config == NULL){
        printf("Error: no se pudo cargar el config\n");
        return EXIT_FAILURE;
    }
    // Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("memory.log", "MEMORY", 1, log_level);
    //logger = log_create("memory.log", "MEMORY", 1, LOG_LEVEL_INFO); // HAY QUE SACAR DEL CONFIG
    
	char* ip_escucha = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
	

	//INICIO EL KERNEL MEMORY COMO SERVIDOR
	int server = iniciar_servidor(ip_escucha, puerto_escucha);

    if(server == -1){
        log_error(logger, "No se pudo iniciar el servidor");
        return EXIT_FAILURE;
    }   

	log_info(logger, "Kernel Memory listo para recibir conexiones");

	while(1){
		int cliente = esperar_cliente(server);
	
        if(cliente == -1){
            log_error(logger, "Error al aceptar cliente");
            //config_destroy(config);
			//log_destroy(logger);
			//return EXIT_FAILURE;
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

void iterator (char* value){
                    log_info(logger, "%s", value);
                }