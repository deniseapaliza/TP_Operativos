#include "kernel_comunicaciones.h"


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


    //hilo para que se quede escuchando para siempre al memory a ver si llegan sticks
    pthread_t hilo_escucha_memory;
    pthread_create(&hilo_escucha_memory, NULL, hilo_escuchar_memoria, NULL);
    pthread_detach(hilo_escucha_memory);

}


void* hilo_escuchar_memoria(void* arg) {
    while(1) {
        int cod_op = recibir_operacion(fd_kernel_memory);
        
        switch(cod_op) {
            case NOTIF_MAS_MEMORIA:
                log_info(logger, "Memory me avisó que conectaron un Stick nuevo");
               // TODO  ver_de_des_suspender_procesos(); 
                break;
                
            case NOTIF_FIN_COMPACTACION:
                //mensaje para el futuro°°°
                break;
                
            case -1:
                log_error(logger, "Se desconectó el Kernel Memory");
                return NULL;
        }
    }
}


/*TODO
void ver_de_des_suspender_procesos() {
    //le pregintamos al memory, hay qe desuspender?
    //si dice si, mandamos al swap

}
*/


void* escuchar_kernel_memory(void* arg) {
   while (1) {
       op_code op = recibir_operacion(fd_kernel_memory);
       if (op == -1) break;
       switch (op) {
           case NOTIF_MAS_MEMORIA:
               log_info(logger, "## Hay más memoria disponible");
               // despertar procesos bloqueados si aplica
               break;
           default:
               log_warning(logger, "Mensaje desconocido de KM: %d", op);
               break;
       }
   }
   return NULL;
}




/*void enviar_proceso_a_cpu(int socket_cpu, t_contexto* ctx) {
    t_paquete* paquete = crear_paquete(PEDIR_CONTEXTO);
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);
}*/


void enviar_pid_cpu(int socket_cpu, int pid) {
    op_code codigo = EJECUTAR_PROCESO;

    send(socket_cpu, &codigo, sizeof(op_code), 0);
    send(socket_cpu, &pid, sizeof(int), 0);
    
    log_info(logger, "## Proceso PID %d enviado a CPU (Socket: %d)", pid, socket_cpu);

}

void enviar_contexto_a_cpu(t_pcb* pcb, int socket_cpu) {
    // el proceso sigue ejecutando, lo devolvemos a la CPU
    enviar_pid_cpu(socket_cpu, pcb->pid);
    iniciar_quantum(pcb, socket_cpu);
}

void despachar_proceso(t_pcb* pcb, int fd_cpu) {
    // 1. Cambiamos el estado del PCB administrativo
    pcb->estado = EXEC;
    log_info(logger, "## (%d) Pasa del estado READY al estado EXEC", pcb->pid);

    // 2. Le enviamos SOLAMENTE el PID a la CPU [cite: 257]
    // La CPU, al recibir esto, sabrá que debe pedirle el contexto al KM
    //send(fd_cpu, &(pcb->pid), sizeof(int), 0);
    enviar_pid_cpu(fd_cpu, pcb->pid);
}




void* atender_cliente_scheduler(void* arg){
    int socket = *(int*) arg;
    free(arg);

	//Recibir handshake
    int modulo;
    if (recv(socket, &modulo, sizeof(int), MSG_WAITALL)<=0){
		log_error(logger, "Error al recibir handshake. Cortando conexión.");
        close(socket);
        return NULL;
	}

    t_io_interfaz* io_conectada = registrar_cliente_scheduler(socket, modulo);

    atender_peticiones(socket, modulo, io_conectada); 
    return NULL; 
	
}



t_io_interfaz* registrar_cliente_scheduler(int socket, int modulo) {
    t_io_interfaz* io_conectada = NULL;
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
    return io_conectada;
}

	
void destruir_interfaz_io(void* elemento) {
    t_io_interfaz* io = (t_io_interfaz*) elemento;
    
    free(io->nombre); 
    queue_destroy_and_destroy_elements(io->cola_espera, free); 
    pthread_mutex_destroy(&(io->mutex_cola)); 
    free(io); 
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




