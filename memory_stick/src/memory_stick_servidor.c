#include "memory_stick_servidor.h"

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



void* atender_cliente(void* arg) {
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





