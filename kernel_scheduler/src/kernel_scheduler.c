#include "kernel_scheduler.h"

t_log* logger;
t_config* config;

int fd_cpu;

int main(int argc, char* argv[]) {
    // 1. Validaciones iniciales
    if (argc < 2) {
        printf("Uso: %s [CONFIG]\n", argv[0]);
        return EXIT_FAILURE;
    }

    // 2. Inicialización de módulos internos
    iniciar_configuracion(argv[1]);
    iniciar_logger();
    iniciar_planificador();

    // 3. Conexiones iniciales 
    conectar_a_kernel_memory(); 

    // 4. Puesta en marcha del servidor
    ejecutar_servidor_kernel(); 

    // 5. Cleanup 
    terminar_kernel();
    return EXIT_SUCCESS;
}

/*void iterator(char* value) {
	log_info(logger,"%s", value);
}*/

void* atender_cliente_scheduler(void* arg)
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
                                
            // le mandamos el id del proceso a la CPU para que lo ejecute
            enviar_pid_cpu(id_cpu);
                                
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
            break; 
        }
		switch (cod_op) {
            case DEVOLUCION_EXIT: {
                t_contexto* ctx = recibir_contexto(socket);
                planificador_finalizar_proceso(ctx, socket);
                break;
            }
            case DEVOLUCION_IO: {
                t_contexto* ctx = recibir_contexto(socket);
                int tiempo_bloqueo = recibir_entero(socket); 
                planificador_bloquear_proceso(ctx, tiempo_bloqueo, socket);
                break;
            }
            case DESALOJO_RR: {
                t_contexto* ctx = recibir_contexto(socket);
                planificador_desalojar_proceso(ctx);
                break;
            }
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

/*void enviar_proceso_a_cpu(int socket_cpu, t_contexto* ctx) {
    t_paquete* paquete = crear_paquete(PEDIR_CONTEXTO);
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);
}*/
void iniciar_configuracion(char* path) {
    config = config_create(path);
    if (config == NULL) {
        fprintf(stderr, "Error: No se pudo cargar el config\n");
        exit(EXIT_FAILURE);
    }
}

void iniciar_logger() {
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);
    logger = log_create("kernel.log", "KERNEL", 1, log_level);
}

void terminar_kernel() {
    config_destroy(config);
    log_destroy(logger);
}

void ejecutar_servidor_kernel() {
    char* ip = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto = config_get_string_value(config, "PUERTO_ESCUCHA");

    int server_fd = iniciar_servidor(ip, puerto); 
    log_info(logger, "Kernel Scheduler listo para recibir conexiones");

    while (1) {
        int socket_cliente = esperar_cliente(server_fd); 
        if (socket_cliente != -1) {
            log_info(logger, "Se conectó un nuevo cliente");
            
            int* socket_ptr = malloc(sizeof(int));
            *socket_ptr = socket_cliente;
            
            pthread_t hilo;
            pthread_create(&hilo, NULL, atender_cliente_scheduler, socket_ptr); // [cite: 1583]
            pthread_detach(hilo);
        } else {
            log_error(logger, "Error al aceptar un cliente");
        }
    }
}

void enviar_pid_cpu(int pid) {
    //un codigo para que cpu sepa como interpretar el id
    op_code codigo = EJECUTAR_PROCESO;
    //se lo mandamos a cpu uqe ahora esta bloqueada en un receive
    send(socket_cpu, &codigo, sizeof(op_code), 0); 
    //ahora si que esta preparada le mdandamos el id
    send(socket_cpu, &pid, sizeof(int), 0);
    
    log_info(logger, "## Proceso PID %d enviado a CPU (Socket: %d)", pid, socket_cpu);

    //send(fd_cpu, &pid, sizeof(int), 0);
    //log_info(logger, "## Proceso PID %d enviado a CPU", pid);
}







