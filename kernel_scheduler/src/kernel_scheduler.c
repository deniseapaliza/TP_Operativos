#include "kernel_scheduler.h"

t_log* logger;
t_config* config;

int fd_cpu;
int fd_kernel_memory;

t_queue* cola_new;
t_queue* cola_ready;
t_queue* cola_exit;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_cola_exit;

sem_t sem_multiprogramacion;
sem_t sem_procesos_new;
sem_t sem_procesos_ready;
sem_t sem_cpu_libre;

t_list* lista_interfaces_io;
t_list* lista_procesos_global;
pthread_mutex_t mutex_lista_global;

int main(int argc, char* argv[]) {
    // 1. Validaciones iniciales
    if (argc < 3) {
        printf("Uso: %s [CONFIG] [PATH_PROCESO]\n", argv[0]);
        return EXIT_FAILURE;
    }

    // 2. Inicialización de módulos internos
    iniciar_configuracion(argv[1]);
    iniciar_logger();
    iniciar_planificador();
    iniciar_lista_mutexes();
    /*
    crear proceso inicial con prioridad máxima
    iniciar_nuevo_proceso(argv[2], 0);
    */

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

    t_io_interfaz* io_conectada = NULL;

	//Loggear
    switch(modulo) {
        case MOD_CPU:
            // recibimos el id
            int id_cpu;
            if(recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0) {
                log_error(logger, "Error al recibir ID CPU");
                close(socket);
                return NULL;
            }

            // registramos como disponible a la cpu
            fd_cpu = socket;
            agregar_cpu(socket); 
            
            log_info(logger, "## CPU %d Conectada", id_cpu);             
            

            // 3. Avisar al planificador que hay una CPU nueva
            
            sem_post(&sem_cpu_libre);

            break;
        
        case MOD_IO:
            char* nombre_io_recibido = recibir_string(socket);
            log_info(logger, "## IO Conectada: %s", nombre_io_recibido);
            
            io_conectada = malloc(sizeof(t_io_interfaz));
            io_conectada->nombre = string_duplicate(nombre_io_recibido); 
            io_conectada->socket_cliente = socket;
            io_conectada->cola_espera = queue_create(); 
            pthread_mutex_init(&(io_conectada->mutex_cola), NULL); 

            pthread_mutex_lock(&mutex_lista_io);
            list_add(lista_interfaces_io, io_conectada);
            pthread_mutex_unlock(&mutex_lista_io);

            free(nombre_io_recibido);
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
            case INIT_PROC:{
                int pid_padre      = recibir_entero(socket);
                char* path         = recibir_string(socket);
                uint32_t prioridad = (uint32_t) recibir_entero(socket);

                log_info(logger, "## (%d) - Solicitó syscall: INIT_PROC", pid_padre);

                iniciar_nuevo_proceso(path, prioridad); // ✔ directo

                free(path);
                break;
            }
            case DEVOLUCION_EXIT: {
                t_contexto* ctx = recibir_contexto(socket);
                // La CPU manda el motivo junto con el contexto
                t_motivo_exit motivo = (t_motivo_exit) recibir_entero(socket);
                planificador_finalizar_proceso(ctx, socket, motivo);
                break;
            }
            /*case DEVOLUCION_IO:{
                t_contexto* ctx = recibir_contexto(socket);
                char* nombre_io_solicitada = recibir_string(socket);
                int tiempo_bloqueo = recibir_entero(socket); 

                t_pcb* pcb_desalojado = buscar_pcb_por_pid(ctx->pid);
                if(pcb_desalojado == NULL){ // FIX: evitar dereferenciar NULL
                    log_error(logger, "PCB no encontrado para PID %d", ctx->pid);
                    destruir_contexto(ctx);
                    free(nombre_io_solicitada);
                    break;
                } 
                actualizar_contexto_en_pcb(pcb_desalojado, ctx);

                t_io_interfaz* io_destino = buscar_interfaz_por_nombre(nombre_io_solicitada);

                if (io_destino != NULL) {
                    pcb_desalojado->estado = BLOCK;
                    pcb_desalojado->tiempo_bloqueo_pendiente = tiempo_bloqueo; // FIX
                    log_info(logger, "PID: %d - Estado Anterior: EXEC - Estado Actual: BLOCK", pcb_desalojado->pid);
                    log_info(logger, "PID: %d - Bloqueado por: %s", pcb_desalojado->pid, io_destino->nombre);

                    //lo meto en la cola EXCLUSIVA de esa I/O
                    pthread_mutex_lock(&(io_destino->mutex_cola));
                    queue_push(io_destino->cola_espera, pcb_desalojado);

                    if (queue_size(io_destino->cola_espera) == 1) {
                        log_info(logger, "Enviando a I/O %s la petición del PID %d por %d unidades", 
                        io_destino->nombre, pcb_desalojado->pid, tiempo_bloqueo);
                     
                        enviar_io_sleep(io_destino->socket_cliente, pcb_desalojado->pid, tiempo_bloqueo);
                    }
                    
                    pthread_mutex_unlock(&(io_destino->mutex_cola));
                    sem_post(&sem_cpu_libre);
                    } 
                    else {
                        log_error(logger, "La interfaz '%s' no existe. Abortando proceso %d.", nombre_io_solicitada, pcb_desalojado->pid);
                        pasar_a_exit(pcb_desalojado);
                        sem_post(&sem_cpu_libre);
                        }

                    free(nombre_io_solicitada);
                    destruir_contexto(ctx);
                    break;
            }*/
            case DESALOJO_RR: {
                t_contexto* ctx = recibir_contexto(socket);
                planificador_desalojar_proceso(ctx);
                break;
            }/*
            case FIN_IO:{
                int pid_terminado = recibir_entero(socket); 

                if(io_conectada == NULL){ // FIX: evitar segfault si no es IO
                    log_error(logger, "FIN_IO recibido pero no hay IO asociada");
                    break;
                }

                log_info(logger, "La interfaz %s terminó de atender al PID %d", io_conectada->nombre, pid_terminado);

                pthread_mutex_lock(&(io_conectada->mutex_cola));
                t_pcb* pcb_a_despertar = queue_pop(io_conectada->cola_espera);

                if (pcb_a_despertar != NULL && pcb_a_despertar->pid == pid_terminado) {
                    pcb_a_despertar->estado = READY;
                    log_info(logger, "PID: %d - Estado Anterior: BLOCK - Estado Actual: READY", pcb_a_despertar->pid);
                    
                    pthread_mutex_lock(&mutex_cola_ready);
                    queue_push(cola_ready, pcb_a_despertar);
                    pthread_mutex_unlock(&mutex_cola_ready);
                    
                    sem_post(&sem_procesos_ready); 
                }

                //verifico si quedo algo mas en la fila IO
                if (!queue_is_empty(io_conectada->cola_espera)) {
                    t_pcb* pcb_siguiente = queue_peek(io_conectada->cola_espera);
                    
                    int tiempo_siguiente = pcb_siguiente->tiempo_bloqueo_pendiente; 
                    
                    log_info(logger, "Enviando a I/O %s la petición encolada del PID %d", io_conectada->nombre, pcb_siguiente->pid);
                    enviar_io_sleep(io_conectada->socket_cliente, pcb_siguiente->pid, tiempo_siguiente);
                }

                pthread_mutex_unlock(&(io_conectada->mutex_cola));
                break;
            }  */
            case OP_IO_SLEEP:   handle_io_sleep(socket);              break;
            case OP_IO_STDIN:   handle_io_stdin(socket);              break;
            case OP_IO_STDOUT:  handle_io_stdout(socket);             break;
            case FIN_IO:        handle_io_fin(socket, io_conectada);  break;
            case OP_MUTEX_CREATE: {
                t_contexto* ctx = recibir_contexto(socket); // socket_cliente
                char* nombre_mutex = recibir_string(socket); 

                t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
                actualizar_contexto_en_pcb(pcb, ctx);

                crear_mutex(pcb, nombre_mutex);
                enviar_contexto_a_cpu(pcb, socket); 

                free(nombre_mutex);
                destruir_contexto(ctx);
                break;
            }
            case OP_MUTEX_LOCK:{
                t_contexto* ctx = recibir_contexto(socket); 
                char* nombre_mutex = recibir_string(socket); 
        
                t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
                actualizar_contexto_en_pcb(pcb, ctx);

                mutex_lock(pcb, nombre_mutex, socket); 

                if (pcb->estado == EXEC) {
                enviar_contexto_a_cpu(pcb, socket); 
                }

                free(nombre_mutex);
                destruir_contexto(ctx);
                break;
            }
            case OP_MUTEX_UNLOCK: {
                t_contexto* ctx = recibir_contexto(socket); 
                char* nombre_mutex = recibir_string(socket); 
        
                t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
                actualizar_contexto_en_pcb(pcb, ctx);
        
                mutex_unlock(pcb, nombre_mutex, socket); 
                enviar_contexto_a_cpu(pcb, socket); 

                free(nombre_mutex);
                destruir_contexto(ctx);
                break;
            }
            case MENSAJE:{
                recibir_mensaje(socket);
                break;
            }
            case PAQUETE:{
                t_list* lista = recibir_paquete(socket);
                log_info(logger, "Me llegaron valores en paquete.");
                
                void iterator (char* value){
                    log_info(logger, "%s", value);
                }
                list_iterate(lista, (void*) iterator);
                list_destroy_and_destroy_elements(lista, free);                
                break;
            }  
            default:{
                log_warning(logger, "Operacion desconocida.");
                break;
            }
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

void destruir_interfaz_io(void* elemento) {
    t_io_interfaz* io = (t_io_interfaz*) elemento;
    
    free(io->nombre); 
    queue_destroy_and_destroy_elements(io->cola_espera, free); 
    pthread_mutex_destroy(&(io->mutex_cola)); 
    free(io); 
}

void terminar_kernel() {
    queue_destroy_and_destroy_elements(cola_new, free); 
    queue_destroy_and_destroy_elements(cola_ready, free);
    queue_destroy_and_destroy_elements(cola_exit, free);

    pthread_mutex_destroy(&mutex_cola_new);
    pthread_mutex_destroy(&mutex_cola_ready);
    pthread_mutex_destroy(&mutex_cola_exit);

    sem_destroy(&sem_multiprogramacion);
    sem_destroy(&sem_procesos_new);
    sem_destroy(&sem_procesos_ready);
    sem_destroy(&sem_cpu_libre);

    list_destroy_and_destroy_elements(lista_interfaces_io, destruir_interfaz_io);
    pthread_mutex_destroy(&mutex_lista_io);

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

void enviar_pid_cpu(int socket_cpu, int pid) {
    op_code codigo = EJECUTAR_PROCESO;

    send(socket_cpu, &codigo, sizeof(op_code), 0);
    send(socket_cpu, &pid, sizeof(int), 0);
    
    log_info(logger, "## Proceso PID %d enviado a CPU (Socket: %d)", pid, socket_cpu);

    //send(fd_cpu, &pid, sizeof(int), 0);
    //log_info(logger, "## Proceso PID %d enviado a CPU", pid);
}

/*t_io_interfaz* buscar_interfaz_por_nombre(char* nombre_buscado) {
    bool coincide_nombre(void* elemento) {
        t_io_interfaz* io = (t_io_interfaz*) elemento;
        return string_equals_ignore_case(io->nombre, nombre_buscado);
    }

    pthread_mutex_lock(&mutex_lista_io);
    t_io_interfaz* io_encontrada = list_find(lista_interfaces_io, coincide_nombre);
    pthread_mutex_unlock(&mutex_lista_io);

    return io_encontrada;
}

void enviar_io_sleep(int socket_io, int pid, int tiempo_bloqueo) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PETICION_IO_SLEEP;
    
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &tiempo_bloqueo, sizeof(int));
    
    enviar_paquete(paquete, socket_io);
    eliminar_paquete(paquete);
}*/

void enviar_contexto_a_cpu(t_pcb* pcb, int socket_cpu) {
    // el proceso sigue ejecutando, lo devolvemos a la CPU
    enviar_pid_cpu(socket_cpu, pcb->pid);
    iniciar_quantum(pcb, socket_cpu);
}





