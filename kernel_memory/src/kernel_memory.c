#include "kernel_memory.h"

extern t_log* logger;
extern t_config* config;
extern int fd_kernel_memory;

t_log* logger;
t_config* config;
t_list* lista_sticks_disponibles;

void* atender_cliente(void* arg){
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
            
            int cant_sticks = list_size(lista_sticks_disponibles);
            send(socket, &cant_sticks, sizeof(int), 0);
            for(int i = 0; i < cant_sticks; i++){
                t_info_stick* stick = list_get(lista_sticks_disponibles, i);
                
                int len_ip = strlen(stick->ip) + 1;
                int len_puerto = strlen(stick->puerto) + 1;
                send(socket, &len_ip, sizeof(int), 0);
                send(socket, stick->ip, len_ip, 0);
                send(socket, &len_puerto, sizeof(int), 0);
                send(socket, stick->puerto, len_puerto, 0);
            }
            log_info(logger, "Le envié a la CPU %d las ubicaciones de %d Memory Sticks", id_cpu, cant_sticks);
            break;

        case MOD_KERNEL:
            log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", socket);
            break;
		
		case MOD_MEMORY_STICK:
            int tamanio;
            recv(socket, &tamanio, sizeof(int), MSG_WAITALL);

            // Recibimos IP
            int len_ip;
            recv(socket, &len_ip, sizeof(int), MSG_WAITALL);
            char* ip = malloc(len_ip);
            recv(socket, ip, len_ip, MSG_WAITALL);

            // Recibimos Puerto
            int len_puerto;
            recv(socket, &len_puerto, sizeof(int), MSG_WAITALL);
            char* puerto = malloc(len_puerto);
            recv(socket, puerto, len_puerto, MSG_WAITALL);

            // Lo guardamos en la lista global
            t_info_stick* info = malloc(sizeof(t_info_stick));
            info->ip = ip;
            info->puerto = puerto;
            list_add(lista_sticks_disponibles, info);

            //log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio, ip, puerto);
            log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio);
            break;
		
		case MOD_SWAP:
            log_info(logger, "## SWAP Conectado");
            break;

        case FETCH_INSTRUCCION: 
            t_fetch_req req;
            
            if (recv(socket, &req, sizeof(t_fetch_req), MSG_WAITALL) <= 0) {
                log_error(logger, "Error al recibir petición de fetch de la CPU");
                break;
            }

            log_info(logger, "Solicitud de instrucción - PID: %d - PC: %d", req.pid, req.pc);

            // MOCK TEMPORAL (Para probar que la CPU funcione en ráfaga)
            char* instruccion;
            if (req.pc == 0) {
                instruccion = "SET AX 1";
            } else if (req.pc == 1) {
                instruccion = "SET BX 2";
            } else if (req.pc == 2) {
                instruccion = "IO_GEN_SLEEP 1000";
            } else {
                instruccion = "EXIT";
            }

            //Calcular tamaño exacto de la cadena
            int size_instruccion = strlen(instruccion) + 1;

            //Enviar el tamaño a la CPU
            if (send(socket, &size_instruccion, sizeof(int), 0) == -1) {
                log_error(logger, "Error al enviar tamaño de instrucción a CPU");
                break;
            }

            if (send(socket, instruccion, size_instruccion, 0) == -1) {
                log_error(logger, "Error al enviar la instrucción a CPU");
                break;
            }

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
    if (argc < 2) {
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
	
    lista_sticks_disponibles = list_create();
    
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