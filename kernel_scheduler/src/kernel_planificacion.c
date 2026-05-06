#include "kernel_planificacion.h" 

//t_config* config;

uint32_t generador_pid = 0;

extern sem_t sem_cpu_libre;
extern sem_t sem_multiprogramacion;


void iniciar_planificador(){
    
    cola_new = queue_create();
    cola_ready = queue_create();
    cola_exit = queue_create();
    cola_block = queue_create();

    // FIX: faltaba inicializar lista global
    lista_procesos_global = list_create();
    //lista_mutex_global = list_create(); tenemos lista_mutex
    
    pthread_mutex_init(&mutex_lista_mutex, NULL);
    pthread_mutex_init(&mutex_lista_global, NULL);
    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    pthread_mutex_init(&mutex_cola_exit, NULL);
    pthread_mutex_init(&mutex_cola_block, NULL);


    // FIX: inicializar lista de CPUs (antes faltaba → SEGFAULT)
    cpus = list_create();
    pthread_mutex_init(&mutex_cpus, NULL);

    int grado_multiprogramacion = config_get_int_value(config, "GRADO_MULTIPROGRAMACION");

    sem_init(&sem_multiprogramacion, 0, grado_multiprogramacion);
    sem_init(&sem_procesos_new, 0, 0);
    sem_init(&sem_procesos_ready, 0, 0);
    sem_init(&sem_cpu_libre, 0, 0);

    lista_interfaces_io = list_create();
    pthread_mutex_init(&mutex_lista_io, NULL);
      
    // pongo para crear el hilo despues de inicializar las estructuras y creo que estaba alrevez tipo la funcion se llamaba hilo_planificador_corto_plazo abajo
    pthread_t hilo_planificador;
    pthread_create(&hilo_planificador, NULL, hilo_planificador_corto_plazo, NULL); 
    pthread_detach(hilo_planificador);

    pthread_t hilo_largo_plazo;
    pthread_create(&hilo_largo_plazo, NULL, hilo_planificador_largo_plazo, NULL);
    pthread_detach(hilo_largo_plazo);

    log_info(logger, "Planificador inciliazado correctamente.");
}

void iniciar_nuevo_proceso(char* path_instrucciones, uint32_t prioridad){
    t_pcb* nuevo_proceso = malloc(sizeof(t_pcb));

    nuevo_proceso->pid               = generador_pid++;
    nuevo_proceso->estado            = NEW;
    nuevo_proceso->prioridad         = prioridad;
    nuevo_proceso->prioridad_actual  = prioridad;
    nuevo_proceso->program_counter   = 0;
    nuevo_proceso->tiempo_ejecutado  = 0;
    nuevo_proceso->tiempo_bloqueo_pendiente = 0;
    nuevo_proceso->contexto          = NULL;
    nuevo_proceso->recurso_esperando = NULL;

    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", nuevo_proceso->pid);

    solicitar_creacion_en_memoria(nuevo_proceso->pid, path_instrucciones);

    pthread_mutex_lock(&mutex_lista_global);
    list_add(lista_procesos_global, nuevo_proceso);
    pthread_mutex_unlock(&mutex_lista_global);

    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, nuevo_proceso);
    pthread_mutex_unlock(&mutex_cola_new);

    sem_post(&sem_procesos_new);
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

    loguear_cola_ready();
    sem_post(&sem_procesos_ready);
}

//funcion auxiliar para el list_map
static uint32_t* extraer_pid(t_pcb* pcb) {
    uint32_t* pid = malloc(sizeof(uint32_t));
    *pid = pcb->pid;
    return pid;
}

void loguear_cola_ready() {
    char* algoritmo = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    
    pthread_mutex_lock(&mutex_cola_ready);
    
    t_list* pids_list = list_map(cola_ready->elements, (void*) extraer_pid);
    
    char* pids_string = string_from_format("%s", "[");
    for(int i = 0; i < list_size(pids_list); i++) {
        uint32_t* pid = list_get(pids_list, i);
        string_append_with_format(&pids_string, "%d", *pid);
        if (i < list_size(pids_list) - 1) {
            string_append(&pids_string, ", ");
        }
    }
    string_append(&pids_string, "]");

    log_info(logger, "Cola Ready %s: %s", algoritmo, pids_string);

    pthread_mutex_unlock(&mutex_cola_ready);

    list_destroy_and_destroy_elements(pids_list, free);
    free(pids_string);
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
        sem_wait(&sem_procesos_ready);
        sem_wait(&sem_cpu_libre);

        pthread_mutex_lock(&mutex_cola_ready);
        t_pcb* pcb = queue_pop(cola_ready);
        pthread_mutex_unlock(&mutex_cola_ready);

        pasar_a_exec(pcb);
    }
    return NULL;
}

void* hilo_planificador_largo_plazo(void* arg) {
    while(1) {
        sem_wait(&sem_procesos_new);
        sem_wait(&sem_multiprogramacion);

        pthread_mutex_lock(&mutex_cola_new);
        t_pcb* pcb = queue_pop(cola_new);
        pthread_mutex_unlock(&mutex_cola_new);

        log_info(logger, "## PID: %d - Sale de estado NEW", pcb->pid);

        pasar_a_ready(pcb);
    }
    return NULL;
}

/*void pasar_a_exec(t_pcb* pcb) {
    pcb->estado = EXEC;
    log_info(logger, "## PID: %d - Estado Anterior: READY - Estado Actual: EXEC", pcb->pid);
    
    t_cpu* cpu_libre = obtener_cpu_libre(); //
    
    if(cpu_libre != NULL) {
        cpu_libre->libre = false;
        cpu_libre->proceso_actual = pcb;
        
        enviar_pid_cpu(cpu_libre->socket, pcb->pid);
        
        //para RR
        iniciar_quantum(pcb, cpu_libre->socket);
    }
}*/

void pasar_a_exec(t_pcb* pcb){
    pcb->estado = EXEC;
    log_info(logger, "## PID: %d - Estado Anterior: READY - Estado Actual: EXEC", pcb->pid);

    t_cpu* cpu = obtener_cpu_libre();

    // FIX: antes perdías el proceso si no había CPU
    if(cpu == NULL){
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_cola_ready);

        sem_post(&sem_procesos_ready);
        sem_post(&sem_cpu_libre);
        return;
    }
    pthread_mutex_lock(&mutex_cpus); // FIX: proteger acceso
    cpu->libre = false;
    cpu->proceso_actual = pcb;

    pcb->estado = EXEC;
    pthread_mutex_unlock(&mutex_cpus);
    
    log_info(logger, "## (%d) READY -> EXEC", pcb->pid);

    enviar_pid_cpu(cpu->socket, pcb->pid);

    //para RR
    iniciar_quantum(pcb, cpu->socket);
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
    int q_id_inicio = args->pcb->quantum_id;
    int quantum_ms = config_get_int_value(config, "RR_QUANTUM");
    
    usleep(quantum_ms * 1000);
    
    pthread_mutex_lock(&mutex_lista_global);
    if (args->pcb->estado == EXEC && args->pcb->quantum_id == q_id_inicio) {
        log_info(logger, "## (%d) - Desalojado por fin de quantum", args->pcb->pid);
        enviar_interrupcion_cpu(args->socket_cpu, DESALOJO_RR);
    }
    pthread_mutex_unlock(&mutex_lista_global);

    free(args);
    return NULL;
}

void iniciar_quantum(t_pcb* pcb, int socket_cpu) {
    char* algoritmo = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    
    if (strcmp(algoritmo, "RR") == 0) {
        pcb->quantum_id++;
        
        t_args_quantum* args = malloc(sizeof(t_args_quantum));
        args->pcb = pcb;
        args->socket_cpu = socket_cpu;
        
        pthread_t hilo_timer;
        pthread_create(&hilo_timer, NULL, timer_quantum, args);
        pthread_detach(hilo_timer); 
    }
}

void planificador_finalizar_proceso(t_contexto* ctx, int socket_cpu, t_motivo_exit motivo) {
    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
    if (pcb == NULL) {
        log_error(logger, "PCB no encontrado para PID %d", ctx->pid);
        destruir_contexto(ctx);
        return;
    }
    // pcb->contexto = ctx; // 1. Actualizar contexto
    actualizar_contexto_en_pcb(pcb, ctx);

    // 2. Cambiar estado
    pcb->estado = EXIT;

    // 3. Liberar recursos del proceso
    liberar_mutex_por_fin_proceso(pcb); 
    
    // 4. Liberar CPU
    marcar_cpu_libre(socket_cpu);

    char* motivo_str;
    switch (motivo) {
        case MOTIVO_EXIT:            motivo_str = "EXIT";       break;
        case MOTIVO_SEG_FAULT:       motivo_str = "SEG_FAULT";  break;
        case MOTIVO_CORRUP_MEM:      motivo_str = "CORRUP_MEM"; break; //(corrupción de memoria)
        default:                     motivo_str = "DESCONOCIDO";break;
    }

    log_info(logger, "PID: %d - Estado Anterior: EXEC - Estado Actual: EXIT", pcb->pid);
    log_info(logger, "## (%d) finalizó su ejecución con motivo de %s", pcb->pid, motivo_str); //Respeta los logs

    // 5. Pasar a cola EXIT
    pthread_mutex_lock(&mutex_cola_exit);
    queue_push(cola_exit, pcb);
    pthread_mutex_unlock(&mutex_cola_exit);

    //log_info(logger, "PID: %d - Estado Anterior: EXEC - Estado Actual: EXIT", pcb->pid);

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

    pthread_mutex_lock(&mutex_cpus); // FIX: proteger lista

    for(int i = 0; i < list_size(cpus); i++){
        t_cpu* cpu = list_get(cpus, i);
        if(cpu->socket == socket_cpu){
            cpu->libre = true;              // FIX: faltaba
            cpu->proceso_actual = NULL;     // FIX: faltaba
            break;
        }
    }

    pthread_mutex_unlock(&mutex_cpus);

    sem_post(&sem_cpu_libre);
}

void actualizar_contexto_en_pcb(t_pcb* pcb, t_contexto* ctx) {
    pcb->program_counter = ctx->PC; 

    if (pcb->contexto == NULL) { // FIX: inicializar si no existe
        pcb->contexto = malloc(sizeof(t_contexto));
    }

    pcb->contexto->PC = ctx->PC;
    pcb->contexto->registros.AX = ctx->registros.AX;
    pcb->contexto->registros.BX = ctx->registros.BX;
    pcb->contexto->registros.CX = ctx->registros.CX;
    pcb->contexto->registros.DX = ctx->registros.DX;
    pcb->contexto->registros.EAX = ctx->registros.EAX;
    pcb->contexto->registros.EBX = ctx->registros.EBX;
    pcb->contexto->registros.ECX = ctx->registros.ECX;
    pcb->contexto->registros.EDX = ctx->registros.EDX;
    pcb->contexto->registros.SI = ctx->registros.SI;
    pcb->contexto->registros.DI = ctx->registros.DI;
}

void pasar_a_exit(t_pcb* pcb) {
    log_info(logger, "PID: %d - Estado Anterior: EXEC - Estado Actual: EXIT", pcb->pid);
    pcb->estado = EXIT;

    pthread_mutex_lock(&mutex_cola_exit);
    queue_push(cola_exit, pcb);
    pthread_mutex_unlock(&mutex_cola_exit);

    sem_post(&sem_multiprogramacion);
}

void planificador_desalojar_proceso(t_contexto* ctx) {
    t_pcb* pcb_desalojado = buscar_pcb_por_pid(ctx->pid);

    if (pcb_desalojado != NULL) {
        actualizar_contexto_en_pcb(pcb_desalojado, ctx);

        log_info(logger, "## (%d) - Desalojado por fin de quantum", pcb_desalojado->pid);
        log_info(logger, "PID: %d - Estado Anterior: EXEC - Estado Actual: READY", pcb_desalojado->pid);
        
        pcb_desalojado->estado = READY;

        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb_desalojado);
        pthread_mutex_unlock(&mutex_cola_ready);

        loguear_cola_ready();
        sem_post(&sem_procesos_ready);
        sem_post(&sem_cpu_libre);

    } else {
        log_error(logger, "Se intentó desalojar un PID %d que no existe en el sistema.", ctx->pid);
    }
    destruir_contexto(ctx);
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

    
   t_io_interfaz* io = buscar_interfaz(pcb->recurso_esperando); 
    
    if (io != NULL) {
        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = OP_IO_SLEEP; // Tu OpCode para I/O
        
        // Empaquetamos PID y Tiempo
        agregar_a_paquete(paquete, &(pcb->pid), sizeof(int));
        agregar_a_paquete(paquete, &tiempo_bloqueo, sizeof(int));
        
        enviar_paquete(paquete, io->socket_cliente);
        eliminar_paquete(paquete);
    } else {
        log_error(logger, "No se encontró la interfaz %s", pcb->recurso_esperando);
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
    pthread_mutex_unlock(&mutex_lista_io);
    return interfaz_encontrada;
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

    sem_post(&sem_procesos_ready);
}