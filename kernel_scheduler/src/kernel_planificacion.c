#include "kernel_planificacion.h" 

uint32_t generador_pid = 0;

extern sem_t sem_cpu_libre;

void iniciar_planificador() {
    cola_new = list_create();
    cola_exit = list_create();
    cola_block = list_create();
    cola_susp_ready= list_create();
    cola_exec = list_create();

    // FIX: faltaba inicializar lista global
    lista_procesos_global = list_create();
    //lista_mutex_global = list_create(); tenemos lista_mutex
    
    pthread_mutex_init(&mutex_lista_mutex, NULL);
    pthread_mutex_init(&mutex_lista_global, NULL);
    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    pthread_mutex_init(&mutex_cola_exit, NULL);
    pthread_mutex_init(&mutex_cola_block, NULL);
    pthread_mutex_init(&mutex_cola_susp_ready, NULL);
    pthread_mutex_init(&mutex_cola_exec, NULL);
    pthread_mutex_init(&mutex_compactacion, NULL);
    pthread_mutex_init(&mutex_fd_km, NULL);

    crear_cola_ready();

    // FIX: inicializar lista de CPUs (antes faltaba → SEGFAULT)
    cpus = list_create();
    pthread_mutex_init(&mutex_cpus, NULL);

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
    
    t_pcb* nuevo_proceso = crear_pcb(generador_pid++, prioridad);

    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", nuevo_proceso->pid);

    solicitar_creacion_en_memoria(nuevo_proceso->pid, path_instrucciones);

    pthread_mutex_lock(&mutex_lista_global);
    list_add(lista_procesos_global, nuevo_proceso);
    pthread_mutex_unlock(&mutex_lista_global);

    pthread_mutex_lock(&mutex_cola_new);
    list_add(cola_new, nuevo_proceso);
    pthread_mutex_unlock(&mutex_cola_new);

    sem_post(&sem_procesos_new);
}

void solicitar_creacion_en_memoria(uint32_t pid, char* path_instrucciones) {
    t_paquete* paquete = crear_paquete(INICIAR_ESTRUCTURAS_MEMORIA);
   
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));

    int tamanio_path = strlen(path_instrucciones) + 1;
    agregar_a_paquete(paquete, path_instrucciones, tamanio_path);

    pthread_mutex_lock(&mutex_fd_km);
    enviar_paquete(paquete, fd_kernel_memory);
    pthread_mutex_unlock(&mutex_fd_km);

    eliminar_paquete(paquete);
}

void  crear_cola_ready(){
    colas_ready = malloc(sizeof(t_list*) * cantidad_colas);

    for (int i = 0; i < cantidad_colas; i++) {
        colas_ready[i] = list_create();
    }

    char* algoritmo = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    if (strcmp(algoritmo, "CMN") == 0) {
        algoritmos_por_cola = config_get_array_value(config, "QUEUES_ALGORITHMS");
    }
}

void chequear_desalojo_por_prioridad(t_pcb* pcb_nuevo) {
    pthread_mutex_lock(&mutex_cpus);

    for (int i = 0; i < list_size(cpus); i++) {
        t_cpu* cpu = list_get(cpus, i);

        if (!cpu->libre && cpu->proceso_actual != NULL) {
            t_pcb* en_ejecucion = cpu->proceso_actual;

            // Si el proceso nuevo tiene MAYOR prioridad (número menor)
            if ((int)pcb_nuevo->prioridad_actual < (int)en_ejecucion->prioridad_actual) {
                log_info(logger,
                    "## (%d) Prioridad: %d - Desalojado por cola más prioritaria por el proceso %d con prioridad %d",
                    en_ejecucion->pid, en_ejecucion->prioridad_actual,
                    pcb_nuevo->pid, pcb_nuevo->prioridad_actual);

                enviar_interrupcion_cpu(cpu->socket_interrupciones, DESALOJO_PRIORIDAD);
                // El proceso desalojado volverá por DEVOLUCION_EXIT o DESALOJO_RR
                // y será reencolado por planificador_desalojar_proceso()
            }
        }
    }

    pthread_mutex_unlock(&mutex_cpus);
}

void pasar_a_ready(t_pcb* pcb){
    pthread_mutex_lock(&mutex_lista_global);
    log_info(logger, "DEBUG pasar_a_ready: PID %d estado actual = %s", pcb->pid, estado_a_string(pcb->estado));
    pthread_mutex_unlock(&mutex_lista_global);


    if (colas_ready == NULL) {
        log_error(logger, "ERROR CRITICO: colas_ready no inicializado");
        return;
    }
    
    pthread_mutex_lock(&mutex_lista_global);
    if (pcb->estado == READY) {
        log_warning(logger, "## (%d) Ya está en READY, no se re-encola", pcb->pid);
        pthread_mutex_unlock(&mutex_lista_global);
        return;
    }
    pthread_mutex_unlock(&mutex_lista_global);

    pthread_mutex_lock(&mutex_lista_global);
    if (pcb->estado == EXIT) {
        log_warning(logger, "## (%d) Está en EXIT, no se encola a READY", pcb->pid);
        pthread_mutex_unlock(&mutex_lista_global);
        return;
    }
    pthread_mutex_unlock(&mutex_lista_global);
    

    pthread_mutex_lock(&mutex_lista_global);
    char* estado_anterior = estado_a_string(pcb->estado);
    pthread_mutex_unlock(&mutex_lista_global);

    char* algoritmo = config_get_string_value(config, "PLANIFICATION_ALGORITHM");

    //lo metemos en ready
    pthread_mutex_lock(&mutex_cola_ready);
    if (strcmp(algoritmo, "CMN") == 0) {
        pthread_mutex_lock(&mutex_lista_global);
        int prio = pcb->prioridad_actual;
        pthread_mutex_unlock(&mutex_lista_global);

        // Validar contra la constante fija
        if (prio < 0) prio = 0;
        if (prio >= cantidad_colas) prio = cantidad_colas - 1;

        list_add(colas_ready[prio], pcb);
        log_info(logger, "## (%d) Encolado en cola READY prioridad %d", pcb->pid, prio);
    } else {
        list_add(colas_ready[0], pcb);
    }
    
    pthread_mutex_lock(&mutex_lista_global);
    pcb->estado = READY;
    pthread_mutex_unlock(&mutex_lista_global);


    log_info(logger, "## (%d) Pasa del estado %s al estado READY", pcb->pid, estado_anterior);
    if (strcmp(algoritmo, "CMN") == 0) {
        reordenar_cola_ready();
    }
   
    pthread_mutex_unlock(&mutex_cola_ready);

    loguear_cola_ready();

    char* preemption = config_get_string_value(config, "QUEUE_PREEMPTION");
    if (strcmp(algoritmo, "CMN") == 0 && strcmp(preemption, "TRUE") == 0) {
        chequear_desalojo_por_prioridad(pcb);
    }

    sem_post(&sem_procesos_ready);
}

void reordenar_cola_ready() {
    for (int i = 0; i < cantidad_colas; i++) {
        list_sort(colas_ready[i], comparar_prioridad);
    }

    log_info(logger, "Cola READY reordenada por prioridad.");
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

    for (int i = 0; i < cantidad_colas; i++) {
        t_list* pids_list = list_map(colas_ready[i], (void*) extraer_pid);

        char* pids_string = string_from_format("[");
        for (int j = 0; j < list_size(pids_list); j++) {
            uint32_t* pid = list_get(pids_list, j);
            string_append_with_format(&pids_string, "%d", *pid);
            if (j < list_size(pids_list) - 1)
                string_append(&pids_string, ", ");
        }
        string_append(&pids_string, "]");

        log_info(logger, "Cola Ready %s (prio %d): %s", algoritmo, i, pids_string);

        list_destroy_and_destroy_elements(pids_list, free);
        free(pids_string);
    }

    pthread_mutex_unlock(&mutex_cola_ready);
}

void iniciar_quantum(t_pcb* pcb, int socket_cpu) {
    char* algoritmo = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    
    bool usar_rr = false; //puede ser la planificacion RR O alguna de las colas multinivel contener RR

    if (strcmp(algoritmo, "RR") == 0) { //Si usa RR 
        usar_rr = true;
    }
    else if(strcmp(algoritmo, "CMN") == 0 && algoritmos_por_cola != NULL) { // si usa CMN, verificamos si ademas una de sus colas usa RR
        int prioridad = pcb->prioridad_actual;
        if(prioridad >= 0 && prioridad < cantidad_colas){
            usar_rr = (strcmp(algoritmos_por_cola[prioridad], "RR") == 0);
        }
    }
    
    if (usar_rr) { //puede ser tanto RR como CMP
        
        
        pthread_mutex_lock(&mutex_lista_global);
        pcb->quantum_id++;
        pthread_mutex_unlock(&mutex_lista_global);
        t_args_quantum* args = malloc(sizeof(t_args_quantum));
        args->pcb = pcb;
        args->socket_cpu = socket_cpu;
        
        pthread_t hilo_timer;
        pthread_create(&hilo_timer, NULL, timer_quantum, args);
        pthread_detach(hilo_timer); 
    }
}

static t_pcb* pop_proceso_mas_prioritario() {
    char* algoritmo = config_get_string_value(config, "PLANIFICATION_ALGORITHM");

    if (strcmp(algoritmo, "CMN") == 0) {
        for (int i = 0; i < cantidad_colas; i++) {
            if (!list_is_empty(colas_ready[i])) {
                return list_remove(colas_ready[i],0);
            }
        }
        return NULL;
    } else {
        if (list_is_empty(colas_ready[0])) {
            return NULL;
        }
        return list_remove(colas_ready[0],0);
    }
}

void* hilo_planificador_corto_plazo(void* arg) {
    while(1) {
        log_debug(logger, "DEBUG: Esperando procesos ready...");
        sem_wait(&sem_procesos_ready);
        
        log_debug(logger, "DEBUG: Esperando CPU libre...");
        sem_wait(&sem_cpu_libre);

        log_debug(logger, "DEBUG: Tengo proceso y CPU, planificando...");

        t_cpu* cpu = obtener_cpu_libre();

        // Si hay una compactación en curso, el mutex estará tomado y el planificador se frenará acá
        pthread_mutex_lock(&mutex_compactacion);
        pthread_mutex_unlock(&mutex_compactacion);

        pthread_mutex_lock(&mutex_cola_ready);
        t_pcb* pcb = pop_proceso_mas_prioritario();

        if (pcb != NULL) {
            pcb->estado = EXEC;          // MARCAR EXEC DENTRO DEL LOCK
        }
        pthread_mutex_unlock(&mutex_cola_ready);

        if (pcb != NULL && cpu != NULL) {
            pasar_a_exec(pcb, cpu); 
        } else {
            if (cpu != NULL) marcar_cpu_libre(cpu->socket);
            if (pcb != NULL) sem_post(&sem_procesos_ready);
        }
    }
    
    return NULL;
}

void* hilo_planificador_largo_plazo(void* arg) {
    while(1) {
        sem_wait(&sem_procesos_new);

        pthread_mutex_lock(&mutex_cola_new);
        t_pcb* pcb = list_remove(cola_new,0);
        pthread_mutex_unlock(&mutex_cola_new);

        log_info(logger, "## PID: %d - Sale de estado NEW", pcb->pid);

        pasar_a_ready(pcb);
    }
    return NULL;
}

void planificador_desalojar_por_compactacion(t_pcb* pcb_desalojado, int socket_cpu) {
    log_info(logger, "## (%d) - Desalojado por compactación", pcb_desalojado->pid);
    log_info(logger, "## (%d) Pasa del estado EXEC al estado READY", pcb_desalojado->pid);
        
    pcb_desalojado->estado = READY;

    pthread_mutex_lock(&mutex_cola_ready);
    char* alg = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
        
    if (strcmp(alg, "CMN") == 0) {
        int prio = pcb_desalojado->prioridad_actual;
        if (prio >= 0 && prio < cantidad_colas)
            list_add_in_index(colas_ready[prio], 0, pcb_desalojado);
    } else {
            list_add_in_index(colas_ready[0], 0, pcb_desalojado);
    }
    pthread_mutex_unlock(&mutex_cola_ready);

    loguear_cola_ready();
        
    sem_post(&sem_procesos_ready);
    marcar_cpu_libre(socket_cpu);
}

void pasar_a_exec(t_pcb* pcb, t_cpu* cpu) {
    pthread_mutex_lock(&mutex_cpus);
    cpu->libre = false;

    cpu->proceso_actual = pcb;
    int socket_cpu = cpu->socket;

    int socket_interrupciones = cpu->socket_interrupciones;

    pthread_mutex_unlock(&mutex_cpus);

    pthread_mutex_lock(&mutex_lista_global);
    pcb->estado = EXEC;
    pthread_mutex_unlock(&mutex_lista_global);

    
    log_info(logger, "## (%d) Pasa del estado READY al estado EXEC", pcb->pid);
    
    
    enviar_pid_cpu(socket_cpu, pcb->pid);
    iniciar_quantum(pcb, socket_interrupciones);
}

void enviar_interrupcion_cpu(int socket_cpu_interrupciones, int motivo_interrupcion) {
    if (send(socket_cpu_interrupciones, &motivo_interrupcion, sizeof(int), 0) == -1) {
        log_error(logger, "Error al enviar la interrupción a la CPU");
    } else {
        log_warning(logger, "Señal de interrupción (%d) enviada a la CPU", motivo_interrupcion);
    }
}

void* timer_quantum(void* arg) {
    t_args_quantum* args = (t_args_quantum*) arg;
    pthread_mutex_lock(&mutex_lista_global);
    int q_id_inicio = args->pcb->quantum_id;
    pthread_mutex_unlock(&mutex_lista_global);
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

void* timer_suspension(void* arg) {
    t_args_suspension* args = (t_args_suspension*) arg;
    t_pcb* pcb = args->pcb;
    free(args);

    int tiempo_suspension = config_get_int_value(config, "SUSPENSION_TIMEOUT");
    usleep(tiempo_suspension * 1000);

    // Fase 1: cambiar estado atómicamente, liberar mutex antes del recv
    pthread_mutex_lock(&mutex_lista_global);
    bool debe_suspender = (pcb->estado == BLOCK);
    if (debe_suspender) {
        pcb->estado = SUSP_BLOCK;
        pcb->timestamp_suspension = (long)time(NULL);
        log_info(logger, "## (%d) Pasa del estado BLOCK al estado SUSP_BLOCK", pcb->pid);

        // Sacarlo de cola_block
        pthread_mutex_lock(&mutex_cola_block);
        for (int i = 0; i < list_size(cola_block); i++) {
            t_pcb* p = list_get(cola_block, i);
            if (p->pid == pcb->pid) {
                list_remove(cola_block, i);
                break;
            }
        }
        pthread_mutex_unlock(&mutex_cola_block);
    }
    pthread_mutex_unlock(&mutex_lista_global); // ← liberar ANTES del recv

    // Fase 2: comunicar con KM sin mutex_lista_global tomado
    if (debe_suspender) {
        t_paquete* p = crear_paquete(SUSPENDER_PROCESO);
        agregar_a_paquete(p, &(pcb->pid), sizeof(int));

        pthread_mutex_lock(&mutex_fd_km);
        enviar_paquete(p, fd_kernel_memory);
        eliminar_paquete(p);
        int ok;
        recv(fd_kernel_memory, &ok, sizeof(int), MSG_WAITALL);
        pthread_mutex_unlock(&mutex_fd_km);

        if (!ok) {
            log_error(logger, "## (%d) KM rechazó la suspensión, volviendo a BLOCK", pcb->pid);
            pthread_mutex_lock(&mutex_lista_global);
            pcb->estado = BLOCK;
            pthread_mutex_unlock(&mutex_lista_global);
        }
    }
    return NULL;
}

void planificador_finalizar_proceso(t_pcb* pcb, int socket_cpu, t_motivo_exit motivo) {
    //Cambiar estado
    pthread_mutex_lock(&mutex_lista_global);
    pcb->estado = EXIT;
    pthread_mutex_unlock(&mutex_lista_global);

    //Liberar recursos del proceso
    liberar_mutex_por_fin_proceso(pcb); 

    pthread_mutex_lock(&mutex_fd_km);
    t_paquete* p = crear_paquete(FINALIZAR_PROCESO_MEMORIA);
    agregar_a_paquete(p, &(pcb->pid), sizeof(int));
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);

    int confirmacion;
    recv(fd_kernel_memory, &confirmacion, sizeof(int), MSG_WAITALL);
    pthread_mutex_unlock(&mutex_fd_km);

    ver_de_des_suspender_procesos();

    char* motivo_str;
    switch (motivo) {
        case MOTIVO_EXIT:                             motivo_str = "EXIT";       break;
        case MOTIVO_SEG_FAULT:                        motivo_str = "SEG_FAULT";  break;
        case MOTIVO_CORRUP_MEM:                       motivo_str = "CORRUP_MEM"; break; //(corrupción de memoria)
        case MOTIVO_ERROR_COMUNICACIONES_CON_MEMORIA: motivo_str = "ERROR_COMUNICACION_CON_MEMORIA"; break;
        default:                                      motivo_str = "DESCONOCIDO";break;
    }

    log_info(logger, "## (%d) Pasa del estado EXEC al estado EXIT", pcb->pid);
    log_info(logger, "## (%d) finalizó su ejecución con motivo de %s", pcb->pid, motivo_str); //Respeta los logs

    // 5. Pasar a cola EXIT
    pthread_mutex_lock(&mutex_cola_exit);
    list_add(cola_exit, pcb);
    pthread_mutex_unlock(&mutex_cola_exit);

    //Liberar CPU
    if (socket_cpu != -1) {
        marcar_cpu_libre(socket_cpu);
    }

    //log_info(logger, "PID: %d - Estado Anterior: EXEC - Estado Actual: EXIT", pcb->pid);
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

    pthread_mutex_lock(&mutex_cpus); //proteger lista

    for(int i = 0; i < list_size(cpus); i++){
        t_cpu* cpu = list_get(cpus, i);
        if(cpu->socket == socket_cpu){
            cpu->libre = true;              
            cpu->proceso_actual = NULL;   
            break;
        }
    }

    pthread_mutex_unlock(&mutex_cpus);

    sem_post(&sem_cpu_libre);
}

void actualizar_contexto_en_pcb(t_pcb* pcb, t_contexto* ctx) {
    pcb->program_counter = ctx->PC; 

    if (pcb->contexto == NULL) { 
        pcb->contexto = malloc(sizeof(t_contexto));
        pcb->contexto->tabla_de_segmentos = list_create();
    }

    pcb->contexto->PC = ctx->PC;
    pcb->contexto->registros = ctx->registros;

    list_destroy_and_destroy_elements(pcb->contexto->tabla_de_segmentos, free);
    
    pcb->contexto->tabla_de_segmentos = list_create();
    for(int i = 0; i < list_size(ctx->tabla_de_segmentos); i++) {
        t_segmento* seg_orig = list_get(ctx->tabla_de_segmentos, i);
        t_segmento* seg_nuevo = malloc(sizeof(t_segmento));
        memcpy(seg_nuevo, seg_orig, sizeof(t_segmento));
        list_add(pcb->contexto->tabla_de_segmentos, seg_nuevo);
    }
}

void pasar_a_exit(t_pcb* pcb) {
    log_info(logger, "## (%d) Pasa del estado EXEC al estado EXIT", pcb->pid);
    
    pthread_mutex_lock(&mutex_lista_global);
    pcb->estado = EXIT;
    pthread_mutex_unlock(&mutex_lista_global);


    liberar_mutex_por_fin_proceso(pcb);

    pthread_mutex_lock(&mutex_cola_exit);
    list_add(cola_exit, pcb);
    pthread_mutex_unlock(&mutex_cola_exit);

}

void planificador_desalojar_proceso(t_pcb* pcb_desalojado, int socket_cpu) {
    
    log_info(logger, "DEBUG desalojar: PID %d estado = %s", pcb_desalojado->pid, estado_a_string(pcb_desalojado->estado));
    
    pthread_mutex_lock(&mutex_lista_global);
    t_estado estado_actual = pcb_desalojado->estado;
    pthread_mutex_unlock(&mutex_lista_global);


    if (estado_actual != EXEC) {
        log_warning(logger, "## (%d) Desalojo por quantum ignorado: el proceso ya está en estado %s", pcb_desalojado->pid, estado_a_string(pcb_desalojado->estado));
        marcar_cpu_libre(socket_cpu);
        return;
    }
    
    log_info(logger, "## (%d) - Desalojado por fin de quantum", pcb_desalojado->pid);
    log_info(logger, "## (%d) Pasa del estado EXEC al estado READY", pcb_desalojado->pid);
        
    pthread_mutex_lock(&mutex_lista_global);
    pcb_desalojado->estado = READY;
    pthread_mutex_unlock(&mutex_lista_global);

    
    char* alg = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
        
    pthread_mutex_lock(&mutex_cola_ready);
    if (strcmp(alg, "CMN") == 0) {
        int prio = pcb_desalojado->prioridad_actual;
        if (prio >= 0 && prio < cantidad_colas)
            list_add(colas_ready[prio], pcb_desalojado);
    } else {
        list_add(colas_ready[0], pcb_desalojado);
    }
        pthread_mutex_unlock(&mutex_cola_ready);

        loguear_cola_ready();
        
        sem_post(&sem_procesos_ready); // Avisamos que hay un nuevo proceso en ready
        
        // 2. AHORA SÍ: Actualizamos la lista de CPUs y liberamos el semáforo correctamente
        marcar_cpu_libre(socket_cpu);
}

bool comparar_prioridad(void* pcb1, void* pcb2) {
    t_pcb* p1 = (t_pcb*)pcb1;
    t_pcb* p2 = (t_pcb*)pcb2;
    
    return p1->prioridad_actual < p2->prioridad_actual; //menor numero mayor prioridad
}

bool comparar_susp_ready(void* a, void* b) {
    t_pcb* pcb1 = (t_pcb*) a;
    t_pcb* pcb2 = (t_pcb*) b;
    
    if (pcb1->prioridad_actual == pcb2->prioridad_actual) {
        return pcb1->timestamp_suspension < pcb2->timestamp_suspension;
    }

    // Asumiendo que MENOR número = MAYOR prioridad
    return pcb1->prioridad_actual < pcb2->prioridad_actual;
}

void ejecutar_bsod() {
    pthread_mutex_lock(&mutex_lista_global);
    
    log_error(logger, "Iniciando protocolo de Blue Screen of Death (BSOD)...");
    
    // Finalizar todos los procesos del sistema
    for(int i = 0; i < list_size(lista_procesos_global); i++) {
        t_pcb* pcb = list_get(lista_procesos_global, i);
        
        log_info(logger, "## (%d) finalizó su ejecución con motivo de CORRUP_MEM", pcb->pid);

        pcb->estado = EXIT;

    }
    
    pthread_mutex_unlock(&mutex_lista_global);
    
    // Cerramos el Scheduler de manera abupta
    log_error(logger, "Sistema detenido por completo debido a BSOD.");
    terminar_kernel();
    exit(EXIT_FAILURE); 
}