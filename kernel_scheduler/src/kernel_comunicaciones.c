#include "kernel_comunicaciones.h"


void conectar_a_kernel_memory(){
	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}


	t_modulo mi_identidad = MOD_KERNEL;
	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    log_info(logger, "## Conectado a Kernel Memory");


    //conexion nueva para las notis del memory
    fd_notificaciones_memoria = crear_conexion(ip, puerto);
	if(fd_notificaciones_memoria == -1){
		log_error(logger, "Error al conectar socket de notificaciones");
		exit(EXIT_FAILURE);
	}
	t_modulo identidad_notif = MOD_KERNEL_NOTIFICACIONES;
	send(fd_notificaciones_memoria, &identidad_notif, sizeof(t_modulo), 0); 
    log_info(logger, "## Socket de notificaciones conectado");


    pthread_t hilo_escucha_memory;
    pthread_create(&hilo_escucha_memory, NULL, hilo_escuchar_memoria, NULL);
    pthread_detach(hilo_escucha_memory);


}

void* hilo_escuchar_memoria(void* arg) {
    while(1) {
        int cod_op = recibir_operacion(fd_notificaciones_memoria);
        
        switch(cod_op) {
            case NOTIF_MAS_MEMORIA:
                log_info(logger, "Memory me avisó que conectaron un Stick nuevo");
                ver_de_des_suspender_procesos(); 
                break;
                
            case NOTIF_FIN_COMPACTACION:
                log_info(logger, "Compactación lista. Verificando procesos suspendidos.");
                ver_de_des_suspender_procesos();
                break;

            case NOTIF_BSOD: // al parecer hacen lo mismo
            case NOTIF_CORRUPCION_MEMORIA:
                log_error(logger, "BSOD: Kernel Memory detectó corrupción (Memory Stick desconectado).");
                ejecutar_bsod();
                break;
                
            case -1:
                log_error(logger, "Se desconectó el Kernel Memory");
                return NULL;
        }
    }
}

void ver_de_des_suspender_procesos() {
    pthread_mutex_lock(&mutex_cola_susp_ready);
    
    if (list_is_empty(cola_susp_ready)) {
        pthread_mutex_unlock(&mutex_cola_susp_ready);
        return; 
    }

    list_sort(cola_susp_ready, comparar_susp_ready);

    int i = 0;
    while (i < list_size(cola_susp_ready)) {
        t_pcb* pcb = list_get(cola_susp_ready, i);
        
        t_paquete* p = crear_paquete(DES_SUSPENDER_PROCESO); // Agregalo en conexiones.h
        agregar_a_paquete(p, &(pcb->pid), sizeof(int));

        int respuesta;
        pthread_mutex_lock(&mutex_fd_km);
        enviar_paquete(p, fd_kernel_memory);
        eliminar_paquete(p);
        // Esperamos la respuesta de la Memoria (1 = OK entró, 0 = No hay espacio)
        recv(fd_kernel_memory, &respuesta, sizeof(int), MSG_WAITALL);
        pthread_mutex_unlock(&mutex_fd_km);
        
    if (respuesta == 1) {
        list_remove(cola_susp_ready, i);
    
        // Si tiene STDIN pendiente, ahora sí tiene memoria para escribirlo
        if (pcb->io_stdin_pendiente) {
            solicitar_escritura_logica_kernel_memory(
            pcb->pid,
            pcb->io_dir_logica,
            pcb->io_stdin_buffer,
            pcb->io_tamanio);

            free(pcb->io_stdin_buffer);
            pcb->io_stdin_buffer    = NULL;
            pcb->io_stdin_pendiente = false;
        }
    
        log_info(logger, "## (%d) Pasa del estado SUSP_READY al estado READY", pcb->pid);
        pasar_a_ready(pcb);
    }else{ 
            break; //i++?
        }
    }
    
    pthread_mutex_unlock(&mutex_cola_susp_ready);
}


/*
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
*/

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

/*void enviar_contexto_a_cpu(t_pcb* pcb, int socket_cpu) {
    // el proceso sigue ejecutando, lo devolvemos a la CPU
    enviar_pid_cpu(socket_cpu, pcb->pid);
    iniciar_quantum(pcb, socket_cpu);
}*/

void enviar_contexto_a_cpu(t_pcb* pcb, int socket_cpu) {
    int socket_interrupciones = -1;

    // Marcar la CPU como ocupada y obtener su socket de interrupciones
    pthread_mutex_lock(&mutex_cpus);
    for (int i = 0; i < list_size(cpus); i++) {
        t_cpu* cpu = list_get(cpus, i);
        if (cpu->socket == socket_cpu) {
            cpu->libre = false;
            cpu->proceso_actual = pcb;
            socket_interrupciones = cpu->socket_interrupciones;
            break;
        }
    }
    pthread_mutex_unlock(&mutex_cpus);

    pcb->estado = EXEC;

    enviar_pid_cpu(socket_cpu, pcb->pid);              
    iniciar_quantum(pcb, socket_interrupciones);        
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
        case MOD_CPU_PROCESOS: {
            // recibimos el id
            int id_cpu;
            if(recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0) {
                log_error(logger, "Error al recibir ID CPU");
                close(socket);
                return NULL;
            }
            registrar_socket_procesos(id_cpu, socket);
            log_info(logger, "## CPU %d Conectada (CANAL PARA PROCESOS)", id_cpu);

            sem_post(&sem_cpu_libre); 

            /*
            // registramos como disponible a la cpu
            fd_cpu = socket;
            agregar_cpu(socket); 
            
            log_info(logger, "## CPU %d Conectada", id_cpu);             
            */
            break;
        }
        
        case MOD_IO: {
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
        }

        case MOD_CPU_INTERRUPCIONES: {
            int id_cpu;
            if(recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0) return NULL;
            
            registrar_socket_interrupciones(id_cpu, socket);
            
            log_info(logger, "## CPU %d Conectada (CANAL PARA INTERRUPCIONES)", id_cpu);
            break;
        }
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


void registrar_socket_procesos(int id_cpu, int socket) {
    pthread_mutex_lock(&mutex_cpus);
    
    bool encontrada = false;
    for(int i = 0; i < list_size(cpus); i++) {
        t_cpu* cpu = list_get(cpus, i);
        if(cpu->id == id_cpu) {
            cpu->socket = socket;
            encontrada = true;
            break;
        }
    }
    

    if(!encontrada) {
        t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
        nueva_cpu->id = id_cpu;
        nueva_cpu->socket = socket;
        nueva_cpu->socket_interrupciones = -1;
        nueva_cpu->libre = true;
        nueva_cpu->proceso_actual = NULL;
        list_add(cpus, nueva_cpu);
    }
    
    pthread_mutex_unlock(&mutex_cpus);
}
void registrar_socket_interrupciones(int id_cpu, int socket) {
    pthread_mutex_lock(&mutex_cpus);
    
    bool encontrada = false;
    for(int i = 0; i < list_size(cpus); i++) {
        t_cpu* cpu = list_get(cpus, i);
        if(cpu->id == id_cpu) {
            cpu->socket_interrupciones = socket;
            encontrada = true;
            break;
        }
    }
    
    if(!encontrada) {
        t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
        nueva_cpu->id = id_cpu;
        nueva_cpu->socket_interrupciones = socket;
        nueva_cpu->socket = -1;
        nueva_cpu->libre = true;
        nueva_cpu->proceso_actual = NULL;
        list_add(cpus, nueva_cpu);
    }
    
    pthread_mutex_unlock(&mutex_cpus);
}

