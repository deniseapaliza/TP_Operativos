#include "kernel_memory.h"

t_log* logger;
t_config* config;
t_list* lista_sticks_disponibles;
t_list* procesos;

void* atender_cliente(void* arg){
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

        /*case FETCH_INSTRUCCION: 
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
        */
        default:
            log_warning(logger, "Se conectó módulo desconocido");
            break;
    }
    
	//ATIENDO PETICIONES
	while (1) {
        
        op_code operacion = recibir_operacion(socket);

        if (operacion == -1) {
            log_warning(logger, "El cliente %d se desconectó.", modulo);
            break; // Salimos del while para terminar el hilo
        }


		switch (operacion){ 
            case INIT_PROC: {
                int pid;
                recv(socket, &pid, sizeof(int), MSG_WAITALL);

                int len;
                recv(socket, &len, sizeof(int), MSG_WAITALL);

                char* path = malloc(len);
                recv(socket, path, len, MSG_WAITALL);

                iniciar_proceso(pid, path);
                free(path);
                break;
            }

            case FETCH_INSTRUCCION: {
                // esta es la estructura donde vamos a recibir el pid y el pc
                t_fetch_req req;

                // recibimos los bytes del socket
                if (recv(socket, &req, sizeof(t_fetch_req), MSG_WAITALL) <= 0) {
                    log_error(logger, "Error fetch");
                    break; // Si falla la recepción, salimos de este case
                }

                // buscamos la instruccion de la lista de procesos
                char* instr = obtener_instruccion(req.pid, req.pc);

                // (si devuelve null enviamos exit)
                if (instr == NULL) instr = "EXIT";

                // calculamos el tamaño. el +1 porque contamos el centinela
                int size = strlen(instr) + 1;

                // mandamos el tamaño paa que cpu sepa cuantoreservar
                send(socket, &size, sizeof(int), 0);

                // le madnamos el string de la isntruccicon
                send(socket, instr, size, 0);


                log_info(logger, "## PID: %d - Obtener instrucción: %d - %s", req.pid, req.pc, instr);
                break;
            }

            case PEDIR_CONTEXTO: {
                int pid;
                recv(socket, &pid, sizeof(int), MSG_WAITALL);
  
                t_proceso_memoria* proceso = buscar_proceso(pid);
                
                if (proceso != NULL) {
                    send(socket, &(p->contexto), sizeof(t_contexto), 0);
                    log_info(logger, "## PID: %d - Contexto enviado a CPU", pid);

                } else
                    log_error(logger, "Error: PID %d no encontrado al pedir contexto", pid);                }
                
                break;
            }

            case GUARDAR_CONTEXTO: {
                t_contexto ctx_nuevo;
    
                    // recibimos estructura con los registros nuevos
                    if (recv(socket, &ctx_nuevo, sizeof(t_contexto), MSG_WAITALL) <= 0) {
                        log_error(logger, "Error al recibir contexto para guardar");
                        break;
                    }
                    
                    // buscamos proceso s/ pid
                    t_proceso_memoria* p = buscar_proceso(ctx_nuevo.pid);
                    
                    if (p != NULL) {
                        // hayq ue sobreescribir el proceso viej ṕor el nuevo
                        p->contexto = ctx_nuevo;
                        
                        log_info(logger, "## PID: %d - Contexto guardado correctamente", ctx_nuevo.pid);
                    } else {
                        log_error(logger, "Error: Intentando guardar contexto de PID inexistente: %d", ctx_nuevo.pid);
                    }
                    break;

            }

            case PEDIR_ESPACIO_LIBRE: {
                int espacio = 1024;
                send(socket, &espacio, sizeof(int), 0);
                break;
            }

            case LEER_MEMORIA:
            case ESCRIBIR_MEMORIA: {
                int ok = 1;
                    send(socket, &ok, sizeof(int), 0);
                log_info(logger, "Operacion memoria (mock)");
                break;
            }

            default:
                log_warning(logger, "Operacion desconocida");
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
    config = config_create(argv[1]);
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
    procesos = list_create();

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
