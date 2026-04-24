#include "kernel_scheduler.h"


t_log* logger;
t_config* config;
int fd_kernel_memory;
int fd_cpu; //ATENDEMOS MAS DE UN CPU, CORREGIR
int fd_io;


int main(int argc, char* argv[]) {
    //Validación argumentos obligatorios
    if (argc < 3) {
        printf("Uso: %s [CONFIG] [PATH_PROCESO]\n", argv[0]);
        return EXIT_FAILURE; 
    }
    
    char* path_proceso_inicial = argv[2]; //(PREGUNTAR)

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
    //implementar

    // ================= SERVIDOR =================
    iniciar_servidor_kernel();

    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}

/*void iterator(char* value) {
	log_info(logger,"%s", value);
}*/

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

    // t_modulo modulo_conectado = recibir_handshake_modulo(socket_cliente); // por si acaso lo comento pero aca creo que ya recibimos el handshake
	//Loggear
    switch(modulo){
        case MOD_CPU:
            int id_cpu;

            if(recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0){
                log_error(logger, "Error al recibir ID CPU");
                close(socket);
                return NULL;
            }
            //fd_cpu = socket; // guardamos fd para poder enviarle procesos luego
            log_info(logger, "## CPU %d Conectada", id_cpu);
            //log_info(logger, "## CPU Conectada");
             
             // PROCESO DE PRUEBA - para verificar que el envío funcion
            //t_contexto ctx = {0};
            //ctx.pid = 0;  
            //ctx.PC = 0;   

            // le mandamos el proceso a la CPU para que lo ejecute
            //enviar_proceso_a_cpu(&ctx);
            
            bool cpu_conectada = true;
            while(cpu_conectada) {
                cpu_conectada = manejar_devolucion_cpu(socket);
            }
            close(socket);

            break;

        case MOD_IO:
            fd_io = socket; // guardo el socket para enviarle mensaje mas adelante
            log_info(logger, "## IO Conectado");
            break;

        default:
            log_warning(logger, "Se conectó módulo desconocido");
            close(socket);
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


bool manejar_devolucion_cpu(int socket_cpu) {
    int motivo_devolucion;
    t_contexto ctx_actualizado;

    //recivo motivo devolucion
    if (recv(socket_cpu, &motivo_devolucion, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(logger, "Se desconectó la CPU o falló el recv del motivo");
        return false;
    }

    //Recibo el contexto con el PC actualizado
    if (recv(socket_cpu, &ctx_actualizado, sizeof(t_contexto), MSG_WAITALL) <= 0) {
        log_error(logger, "Error al recibir el contexto de la CPU");
        return false;
    }

    t_pcb* pcb = buscar_pcb_por_pid(ctx_actualizado.pid);
    if (pcb == NULL) {
        log_error(logger, "Llegó un contexto de un PID que no existe: %d", ctx_actualizado.pid);
        return;
    }
    pcb->program_counter = ctx_actualizado.PC;

    //Transiciones de estado
    switch(motivo_devolucion) {
        case FIN_PROCESO:
            pcb->estado = EXIT;
            log_info(logger, "## PID: %d - Estado Anterior: EXEC - Estado Actual: EXIT", pcb->pid);
            break;

        case DESALOJO_RR:
            pcb->estado = READY;
            log_info(logger, "## PID: %d - Estado Anterior: EXEC - Estado Actual: READY", pcb->pid);
            
            pthread_mutex_lock(&mutex_cola_ready);
            queue_push(cola_ready, pcb); // Vuelve al final de la cola (RR)
            pthread_mutex_unlock(&mutex_cola_ready);
            
            // aviasamos que hay un proceso esperando
            sem_post(&sem_procesos_en_ready); 
            break;

        case OP_IO_SLEEP: {
            pcb->estado = BLOCK;
            log_info(logger, "## PID: %d - Estado Anterior: EXEC - Estado Actual: BLOCK", pcb->pid);
            int tiempo_ms;
            recv(socket_cpu, &tiempo_ms, sizeof(int), MSG_WAITALL);
    
            // se le manda al IO PID, operacion, tiempo 
            send(fd_io, &pcb->pid, sizeof(int), 0); // PDI
            send(fd_io, &(int){OP_IO_SLEEP}, sizeof(int), 0); // operacion
            send(fd_io, &tiempo_ms, sizeof(int), 0); 

            break;
            }
        default:
            log_warning(logger, "Motivo de devolución desconocido: %d", motivo_devolucion);
            break;
    }

    marcar_cpu_como_libre(socket_cpu);
    sem_post(&sem_cpu_libre); 
    return true;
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

void enviar_proceso_a_cpu(t_contexto* ctx) {
    send(fd_cpu, ctx, sizeof(t_contexto), 0);
    log_info(logger, "## Proceso PID %d enviado a CPU", ctx->pid);
}

void iniciar_servidor_kernel() {

    char* ip_escucha = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");

    int server = iniciar_servidor(ip_escucha, puerto_escucha);

    log_info(logger, "Kernel Scheduler listo para recibir conexiones");

    while(1) {

        int cliente = esperar_cliente(server);

        if(cliente == -1){
            log_error(logger, "Error al aceptar cliente");
            continue;
        }

        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = cliente;

        pthread_t hilo;
        pthread_create(&hilo, NULL, atender_cliente, socket_cliente);
        pthread_detach(hilo);
    }
}



