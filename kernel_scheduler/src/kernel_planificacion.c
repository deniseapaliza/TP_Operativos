#include "kernel_planificacion.h" 

t_config* config;

t_queue* cola_new;
t_queue* cola_ready;

uint32_t generador_pid = 0;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;

sem_t sem_procesos_en_ready;
sem_t sem_cpu_libre;
 
void iniciar_planificador(){
    
    cola_new = queue_create();
    cola_ready = queue_create();

    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);

    sem_init(&sem_procesos_en_ready, 0, 0);
    sem_init(&sem_cpu_libre, 0, 0);
      
    // pongo para crear el hilo despues de inicializar las estructuras y creo que estaba alrevez tipo la funcion se llamaba hilo_planificador_corto_plazo abajo
    pthread_t hilo_planificador;
    pthread_create(&hilo_planificador, NULL, hilo_planificador_corto_plazo, NULL); 
    pthread_detach(hilo_planificador);

    log_info(logger, "Planificador inciliazado correctamente.");
}


void iniciar_nuevo_proceso(char* path_instrucciones, uint32_t prioridad){
    t_pcb* nuevo_proceso = malloc(sizeof(t_pcb));

    nuevo_proceso->pid = generador_pid;
    generador_pid++;
    nuevo_proceso->estado = NEW;
    nuevo_proceso->prioridad = prioridad;

    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", nuevo_proceso->pid);

    solicitar_creacion_en_memoria(nuevo_proceso->pid, path_instrucciones);

    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, nuevo_proceso);
    pthread_mutex_unlock(&mutex_cola_new);

    pasar_a_ready(nuevo_proceso);
}

void solicitar_creacion_en_memoria(uint32_t pid, char* path_instrucciones) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INICIAR_ESTRUCTURAS_MEMORIA;
    
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));

    int tamanio_path = strlen(path_instrucciones) + 1;
    agregar_a_paquete(paquete, path_instrucciones, tamanio_path);
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);
}

void pasar_a_ready(t_pcb* pcb){ 

    //lo metemos en ready
    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(cola_ready, pcb);
    pcb->estado = READY;
    log_info(logger, "## (%d) Pasa del estado NEW al estado READY", pcb->pid);
    pthread_mutex_unlock(&mutex_cola_ready);

    sem_post(&sem_procesos_en_ready);
}

void planificar_largo_plazo() {
    // 1. Sacamos el proceso de NEW
    pthread_mutex_lock(&mutex_cola_new);
    if(queue_is_empty(cola_new)){
        pthread_mutex_unlock(&mutex_cola_new);
        return;
    }
    t_pcb* proceso = queue_pop(cola_new);
    pthread_mutex_unlock(&mutex_cola_new);

    log_info(logger, "## PID: %d - Sale de estado NEW", proceso->pid);

    pasar_a_ready(proceso);
}

void* hilo_planificador_corto_plazo(void* arg) {
    while(1) {
        // Esperamos que haya un proceso en READY y una CPU libre
        sem_wait(&sem_procesos_en_ready);
        sem_wait(&sem_cpu_libre);

        pthread_mutex_lock(&mutex_cola_ready);
        t_pcb* pcb = queue_pop(cola_ready);
        pthread_mutex_unlock(&mutex_cola_ready);

        pasar_a_exec(pcb);
    }
    return NULL;
}

void pasar_a_exec(t_pcb* pcb) {
    pcb->estado = EXEC;
    log_info(logger, "## PID: %d - Estado Anterior: READY - Estado Actual: EXEC", pcb->pid);
    
    t_cpu* cpu_libre = obtener_cpu_libre(); //
    
    if(cpu_libre != NULL) {
        cpu_libre->libre = false;
        cpu_libre->proceso_actual = pcb;
        
        enviar_pid_a_cpu(cpu_libre->socket, pcb->pid);
        
        //para RR
        iniciar_quantum(pcb, cpu_libre->socket);
    }
}

void enviar_interrupcion_cpu(int socket_cpu, int motivo_interrupcion) {
    if (send(socket_cpu, &motivo_interrupcion, sizeof(int), 0) == -1) {
        log_error(logger, "Error al enviar la interrupción a la CPU");
    } else {
        log_warning(logger, "Señal de interrupción (%d) enviada a la CPU", motivo_interrupcion);
    }
}

void* timer_quantum(void* arg) {
    t_args_quantum* args = (t_args_quantum*) arg;
    
    int quantum_ms = config_get_int_value(config, "RR_QUANTUM");
    
    usleep(quantum_ms * 1000);
    
    // verificamos si el proceso sigue ejecutando
    if (args->pcb->estado == EXEC) {
        log_info(logger, "## PID: %d - Fin de Quantum, solicitando desalojo", args->pcb->pid);
        enviar_interrupcion_cpu(args->socket_cpu, DESALOJO_RR);
    }

    free(args);
    return NULL;
}

void iniciar_quantum(t_pcb* pcb, int socket_cpu) {
    char* algoritmo = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    
    if (strcmp(algoritmo, "RR") == 0) {
        pthread_t hilo_timer;
        
        t_args_quantum* args = malloc(sizeof(t_args_quantum));
        args->pcb = pcb;
        args->socket_cpu = socket_cpu;
        
        pthread_create(&hilo_timer, NULL, timer_quantum, args);
        pthread_detach(hilo_timer); 
    }
}

void planificador_finalizar_proceso(t_contexto* ctx, int socket_cpu) {
    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);

    pcb->contexto = ctx; 

    pthread_mutex_lock(&mutex_cola_exit);
    queue_push(cola_exit, pcb);
    pthread_mutex_unlock(&mutex_cola_exit);

    log_info(logger, "PID: %d - Estado Anterior: EXEC - Estado Actual: EXIT", pcb->pid);

    marcar_cpu_libre(socket_cpu);

    sem_post(&sem_multiprogramacion); 
}

t_pcb* buscar_pcb_por_pid(int pid_buscado) {
    
    // Función auxiliar anidada que compara los PIDs
    bool coincide_pid(void* elemento) {
        t_pcb* pcb = (t_pcb*) elemento;
        return pcb->pid == pid_buscado;
    }

    pthread_mutex_lock(&mutex_lista_global);
    t_pcb* pcb_encontrado = list_find(lista_procesos_global, coincide_pid);
    pthread_mutex_unlock(&mutex_lista_global);

    return pcb_encontrado;
}

void marcar_cpu_libre(int socket_cpu){
    pthread_mutex_lock(&mutex_lista_cpus);

    for (int i = 0; i < list_size(lista_cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(lista_cpus_conectadas, i);
        
        if (cpu->socket == socket_cpu) {
            cpu->libre = true;
            break;
        }
    }

    pthread_mutex_unlock(&mutex_lista_cpus);

    sem_post(&sem_cpus_libres);
}

t_list* lista_io_conectados; 
pthread_mutex_t mutex_lista_io;
void planificador_bloquear_proceso(t_contexto* ctx, int tiempo_bloqueo, int socket_cpu) {
    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
    pcb->contexto = ctx;
    
    pthread_mutex_lock(&mutex_cola_block);
    queue_push(cola_block, pcb);
    pthread_mutex_unlock(&mutex_cola_block);

    log_info(logger, "PID: %d - Estado Anterior: EXEC - Estado Actual: BLOCK", pcb->pid);

    
   t_io_interfaz* io = buscar_interfaz(nombre_interfaz); 
    
    if (io != NULL) {
        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = IO_GEN_SLEEP; // Tu OpCode para I/O
        
        // Empaquetamos PID y Tiempo
        agregar_a_paquete(paquete, &(pcb->pid), sizeof(int));
        agregar_a_paquete(paquete, &tiempo_bloqueo, sizeof(int));
        
        enviar_paquete(paquete, io->socket);
        eliminar_paquete(paquete);
    } else {
        log_error(logger, "No se encontró la interfaz %s", nombre_interfaz);
    }
}

t_io_interfaz* buscar_interfaz(char* nombre_buscado) {
    t_io_interfaz* interfaz_encontrada = NULL;

    pthread_mutex_lock(&mutex_lista_io);

    for (int i = 0; i < list_size(lista_io_conectados); i++) {
        t_io_interfaz* interfaz_actual = list_get(lista_io_conectados, i);
        
        if (strcmp(interfaz_actual->nombre, nombre_buscado) == 0) {
            interfaz_encontrada = interfaz_actual;
            break;
        }
    }
}

void planificador_desbloquear_proceso(int pid) {
    t_pcb* pcb = buscar_pcb_por_pid(pid);
    
    pthread_mutex_lock(&mutex_cola_block);
    bool coincide_pid(void* elemento) {
        return ((t_pcb*)elemento)->pid == pcb->pid;
    }
    list_remove_by_condition(cola_block->elements, coincide_pid);
    pthread_mutex_unlock(&mutex_cola_block);

    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_cola_ready);

    log_info(logger, "PID: %d - Estado Anterior: BLOCK - Estado Actual: READY", pcb->pid);

    sem_post(&sem_procesos_en_ready);
}