#include "kernel_planificacion.h" 

t_config* config;

t_queue* cola_new;
t_queue* cola_ready;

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

uint32_t generador_pid = 0;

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
        t_contexto ctx;
        ctx.pid = pcb->pid;
        ctx.PC = pcb->program_counter;

        enviar_proceso_a_cpu(&ctx, cpu_libre->socket); // Nota: actualicen enviar_proceso_a_cpu para recibir el socket
        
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

