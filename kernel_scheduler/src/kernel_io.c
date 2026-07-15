#include "kernel_io.h"

// Helpers internos

t_io_interfaz* buscar_interfaz_por_nombre(char* nombre_buscado) {
    bool coincide(void* elem) {
        return string_equals_ignore_case(((t_io_interfaz*)elem)->nombre, nombre_buscado);
    }
    pthread_mutex_lock(&mutex_lista_io);
    t_io_interfaz* io = list_find(lista_interfaces_io, coincide);
    pthread_mutex_unlock(&mutex_lista_io);
    return io;
}

// Despacha la siguiente petición al módulo IO (se llama después de hacer pop en FIN_IO).
void despachar_siguiente_en_io(t_io_interfaz* io) {
    
    pthread_mutex_lock(&io->mutex_cola);

    if (io->ocupado || queue_is_empty(io->cola_espera)) {
        pthread_mutex_unlock(&io->mutex_cola);
        return;
    }

    io->ocupado = true;
    t_pcb* siguiente = queue_peek(io->cola_espera);

        switch (siguiente->io_op_pendiente) { // para que esto funcione l pcb tiene que tener el parametro io_op_pendiente 
                                              // Para que el siguiente proceso tenga la informacion de si se conecta otro IO que tipo de IO es 
            case OP_IO_SLEEP:
                log_info(logger, "Enviando a I/O %s petición de SLEEP (PID %d)", io->nombre, siguiente->pid);
                enviar_io_sleep(io->socket_cliente, siguiente->pid, siguiente->tiempo_bloqueo_pendiente);
                break;
 
            case OP_IO_STDIN:
                log_info(logger, "Enviando a I/O %s petición de STDIN (PID %d)", io->nombre, siguiente->pid);
                enviar_io_stdin(io->socket_cliente, siguiente->pid, siguiente->io_tamanio);
                break;
 
            case OP_IO_STDOUT:
                log_info(logger, "Enviando a I/O %s petición de STDOUT (PID %d)", io->nombre, siguiente->pid);
                
                int pid_stdout = siguiente->pid;
                uint32_t dir_logica = siguiente->io_dir_logica;
                int tamanio = siguiente->io_tamanio;
                pthread_mutex_unlock(&io->mutex_cola);

                void* buf = solicitar_lectura_logica_kernel_memory(pid_stdout, dir_logica, tamanio);

                if (buf != NULL) {
                    enviar_io_stdout(io->socket_cliente, pid_stdout, buf, tamanio);
                    free(buf);
                } else {
                    log_error(logger, "PID %d: error al leer memoria para STDOUT, finalizando con SEG_FAULT", pid_stdout);
                    t_pcb* pcb_err = buscar_pcb_por_pid(pid_stdout);
                    if (pcb_err != NULL) {
                        pthread_mutex_lock(&io->mutex_cola);
                        queue_pop(io->cola_espera);
                        pthread_mutex_unlock(&io->mutex_cola);
                        pasar_a_exit(pcb_err);
                        sem_post(&sem_cpu_libre);
                        despachar_siguiente_en_io(io);
                    }
                }
                return;
            default:
                log_error(logger, "El PID %d tiene una operación I/O pendiente desconocida (%d)", siguiente->pid, siguiente->io_op_pendiente);
                break;
        }
    
    pthread_mutex_unlock(&io->mutex_cola);
}

// Handlers de syscall
void handle_io_sleep(int socket) {
    log_debug(logger, "ENTRE A HANDLE_IO_SLEEP");

    // recibimos el paquete con contexto, nombre_io y tiempo
    t_list* datos = recibir_paquete(socket);
    int indice = 0;

    t_contexto* ctx = malloc(sizeof(t_contexto));
    ctx->pid = *(int*) list_get(datos, indice++);
    ctx->PC = *(uint32_t*) list_get(datos, indice++);
    ctx->registros = *(t_registros*) list_get(datos, indice++);
    
    int cant_segmentos = *(int*) list_get(datos, indice++);
    ctx->tabla_de_segmentos = list_create();
    
    
    for(int i = 0; i < cant_segmentos; i++) {
        t_segmento* seg_recibido = (t_segmento*) list_get(datos, indice++);
        t_segmento* seg = malloc(sizeof(t_segmento));
        
        seg->id_segmento = seg_recibido->id_segmento;
        seg->base = seg_recibido->base;
        seg->limite = seg_recibido->limite;
        
        list_add(ctx->tabla_de_segmentos, seg);
    }


    char* nombre_io = string_duplicate((char*) list_get(datos, indice++));
    int tiempo_ms = *(int*) list_get(datos, indice++);

    list_destroy_and_destroy_elements(datos, free);

    log_info(logger, "## (%d) - Solicitó syscall: SLEEP", ctx->pid);

    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
    if (pcb == NULL) {
        log_error(logger, "## (%d) PCB no encontrado", ctx->pid);
        free(nombre_io);
        destruir_contexto(ctx);
        return;
    }
    actualizar_contexto_en_pcb(pcb, ctx);

    t_io_interfaz* io = buscar_interfaz_por_nombre(nombre_io);
    if (io == NULL) {
        log_error(logger, "## (%d) Interfaz '%s' no encontrada. Finalizando.", pcb->pid, nombre_io);
        pasar_a_exit(pcb);
        marcar_cpu_libre(socket);
        free(nombre_io);
        destruir_contexto(ctx);
        return;
    }
    
    pcb->io_op_pendiente = OP_IO_SLEEP;
    pcb->tiempo_bloqueo_pendiente = tiempo_ms;

    pthread_mutex_lock(&mutex_lista_global);
    pcb->estado = BLOCK;
    pcb->quantum_id++;
    pthread_mutex_unlock(&mutex_lista_global);
    
    
    pthread_mutex_lock(&mutex_cola_block);
    list_add(cola_block, pcb);
    pthread_mutex_unlock(&mutex_cola_block);

    t_args_suspension* args_susp = malloc(sizeof(t_args_suspension));
    args_susp->pcb = pcb;
    pthread_t hilo_susp;
    pthread_create(&hilo_susp, NULL, timer_suspension, args_susp);
    pthread_detach(hilo_susp);

    log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);
    log_info(logger, "PID: %d - Bloqueado por: %s", pcb->pid, nombre_io);

    marcar_cpu_libre(socket);

    pthread_mutex_lock(&io->mutex_cola);
    queue_push(io->cola_espera, pcb);
    int size = queue_size(io->cola_espera);
    pthread_mutex_unlock(&io->mutex_cola);

    if (size == 1) {
        despachar_siguiente_en_io(io);
    }

    //DE mas? marcar_cpu_libre(socket);
    free(nombre_io);
    destruir_contexto(ctx);
}

void handle_io_stdin(int socket) {
    // recibimos el paquete con contexto, nombre_io, dir_logica y tamanio
    t_list* datos = recibir_paquete(socket);
    int indice = 0;

    t_contexto* ctx = malloc(sizeof(t_contexto));
    ctx->pid = *(int*) list_get(datos, indice++);
    ctx->PC = *(uint32_t*) list_get(datos, indice++);
    ctx->registros = *(t_registros*) list_get(datos, indice++);
    
    int cant_segmentos = *(int*) list_get(datos, indice++);
    ctx->tabla_de_segmentos = list_create();


    for(int i = 0; i < cant_segmentos; i++) {
        t_segmento* seg_recibido = (t_segmento*) list_get(datos, indice++);
        t_segmento* seg = malloc(sizeof(t_segmento));
        
        seg->id_segmento = seg_recibido->id_segmento;
        seg->base = seg_recibido->base;
        seg->limite = seg_recibido->limite;
        
        list_add(ctx->tabla_de_segmentos, seg);
    }
    log_debug(logger, "DEBUG: Recibido contexto para PID %d con %d segmentos", ctx->pid, list_size(ctx->tabla_de_segmentos));

    char* nombre_io = string_duplicate((char*) list_get(datos, indice++));
    uint32_t dir_logica = *(uint32_t*) list_get(datos, indice++);
    int tamanio = *(int*) list_get(datos, indice++);

    list_destroy_and_destroy_elements(datos, free);

    log_info(logger, "## (%d) - Solicitó syscall: STDIN", ctx->pid);

    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
    if (pcb == NULL) {
        log_error(logger, "## (%d) PCB no encontrado", ctx->pid);
        free(nombre_io);
        destruir_contexto(ctx);
        return;
    }
    actualizar_contexto_en_pcb(pcb, ctx);

    t_io_interfaz* io = buscar_interfaz_por_nombre(nombre_io);
    if (io == NULL) {
        log_error(logger, "## (%d) Interfaz '%s' no encontrada. Finalizando.", pcb->pid, nombre_io);
        pasar_a_exit(pcb);
        marcar_cpu_libre(socket);
        free(nombre_io);
        destruir_contexto(ctx);
        return;
    }
    pcb->io_op_pendiente = OP_IO_STDIN;
    pcb->io_tamanio = tamanio;
    pcb->io_dir_logica = dir_logica;

    pcb->estado = BLOCK;
    pcb->quantum_id++;
    pthread_mutex_lock(&mutex_cola_block);
    list_add(cola_block, pcb);
    pthread_mutex_unlock(&mutex_cola_block);

    t_args_suspension* args_susp = malloc(sizeof(t_args_suspension));
    args_susp->pcb = pcb;
    pthread_t hilo_susp;
    pthread_create(&hilo_susp, NULL, timer_suspension, args_susp);
    pthread_detach(hilo_susp);

    log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);
    log_info(logger, "PID: %d - Bloqueado por: %s", pcb->pid, nombre_io);

    marcar_cpu_libre(socket);

    pthread_mutex_lock(&io->mutex_cola);
    queue_push(io->cola_espera, pcb);
    int size = queue_size(io->cola_espera);
    pthread_mutex_unlock(&io->mutex_cola);

    if (size == 1) {
        despachar_siguiente_en_io(io);
    }

    free(nombre_io);
    destruir_contexto(ctx);
}

void handle_io_stdout(int socket) {
    // recibimos el paquete con contexto, nombre_io, dir_logica y tamanio
    t_list* datos = recibir_paquete(socket);
    int indice = 0;

    t_contexto* ctx = malloc(sizeof(t_contexto));
    ctx->pid = *(int*) list_get(datos, indice++);
    ctx->PC = *(uint32_t*) list_get(datos, indice++);
    ctx->registros = *(t_registros*) list_get(datos, indice++);
    
    int cant_segmentos = *(int*) list_get(datos, indice++);
    ctx->tabla_de_segmentos = list_create();
    
    for(int i = 0; i < cant_segmentos; i++) {
        t_segmento* seg_recibido = (t_segmento*) list_get(datos, indice++);
        t_segmento* seg = malloc(sizeof(t_segmento));
        
        seg->id_segmento = seg_recibido->id_segmento;
        seg->base = seg_recibido->base;
        seg->limite = seg_recibido->limite;
        
        list_add(ctx->tabla_de_segmentos, seg);
    }

    char* nombre_io = string_duplicate((char*) list_get(datos, indice++));
    uint32_t dir_logica = *(uint32_t*) list_get(datos, indice++);
    int tamanio = *(int*) list_get(datos, indice++);

    list_destroy_and_destroy_elements(datos, free);

    log_info(logger, "## (%d) - Solicitó syscall: STDOUT", ctx->pid);

    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
    if (pcb == NULL) {
        log_error(logger, "## (%d) PCB no encontrado", ctx->pid);
        free(nombre_io);
        destruir_contexto(ctx);
        return;
    }
    actualizar_contexto_en_pcb(pcb, ctx);

    t_io_interfaz* io = buscar_interfaz_por_nombre(nombre_io);
    if (io == NULL) {
        log_error(logger, "## (%d) Interfaz '%s' no encontrada. Finalizando.", pcb->pid, nombre_io);
        pasar_a_exit(pcb);
        marcar_cpu_libre(socket);
        free(nombre_io);
        destruir_contexto(ctx);
        return;
    }

    pcb->io_op_pendiente = OP_IO_STDOUT;
    pcb->io_tamanio = tamanio;
    pcb->io_dir_logica = dir_logica;

    pcb->estado = BLOCK;
    pcb->quantum_id++;
    pthread_mutex_lock(&mutex_cola_block);
    list_add(cola_block, pcb);
    pthread_mutex_unlock(&mutex_cola_block);    

    t_args_suspension* args_susp = malloc(sizeof(t_args_suspension));
    args_susp->pcb = pcb;
    pthread_t hilo_susp; 
    pthread_create(&hilo_susp, NULL, timer_suspension, args_susp);
    pthread_detach(hilo_susp);

    log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);
    log_info(logger, "PID: %d - Bloqueado por: %s", pcb->pid, nombre_io);

    marcar_cpu_libre(socket);

    pthread_mutex_lock(&io->mutex_cola);
    queue_push(io->cola_espera, pcb);
    int size = queue_size(io->cola_espera);
    pthread_mutex_unlock(&io->mutex_cola);

    if (size == 1) {
        despachar_siguiente_en_io(io);
    }

    // DE MAS? marcar_cpu_libre(socket);
    free(nombre_io);
    destruir_contexto(ctx);
}

void handle_io_fin(int socket, t_io_interfaz* io_conectada) {
    if (io_conectada == NULL) {
        log_error(logger, "FIN_IO recibido pero no hay IO asociada al socket");
        return;
    }
 
    t_list* datos = recibir_paquete(socket);
    int pid_terminado = *(int*) list_get(datos, 0);

    pthread_mutex_lock(&io_conectada->mutex_cola);
    t_pcb* pcb_despertado = queue_pop(io_conectada->cola_espera);
    io_conectada->ocupado = false;
    pthread_mutex_unlock(&io_conectada->mutex_cola);
 
    if (pcb_despertado == NULL || (int)pcb_despertado->pid != pid_terminado) {
        log_error(logger, "FIN_IO: PID %d no coincide con el frente de la cola", pid_terminado);
        if (pcb_despertado != NULL) {
            pthread_mutex_lock(&io_conectada->mutex_cola);
            queue_push(io_conectada->cola_espera, pcb_despertado);
            pthread_mutex_unlock(&io_conectada->mutex_cola);
        }
        list_destroy_and_destroy_elements(datos, free);
        despachar_siguiente_en_io(io_conectada);
        return;
    }

    pthread_mutex_lock(&mutex_cola_block);
    for (int i = 0; i < list_size(cola_block); i++) {
        t_pcb* p = list_get(cola_block, i);
        if (p->pid == pcb_despertado->pid) {
            list_remove(cola_block, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_cola_block);
    
    // NUEVO: Protegemos la lectura del estado del PCB para evitar Data Races
    pthread_mutex_lock(&mutex_lista_global);
    t_estado estado_actual = pcb_despertado->estado;
    pthread_mutex_unlock(&mutex_lista_global);

    if (pcb_despertado->io_op_pendiente == OP_IO_STDIN) {
        char* texto_ingresado = (char*) list_get(datos, 1);

        // USAMOS NUESTRA VARIABLE estado_actual
        if (estado_actual == SUSP_BLOCK) {
            // Guardar para escribir después de des-suspender
            pcb_despertado->io_stdin_buffer = malloc(pcb_despertado->io_tamanio);
            memcpy(pcb_despertado->io_stdin_buffer, texto_ingresado, pcb_despertado->io_tamanio);
            pcb_despertado->io_stdin_pendiente = true;
        } else {
            // Proceso tiene memoria, escribir ahora
            solicitar_escritura_logica_kernel_memory(
                pcb_despertado->pid,
                pcb_despertado->io_dir_logica,
                texto_ingresado,
                pcb_despertado->io_tamanio
            );
        }
    }

    list_destroy_and_destroy_elements(datos, free);
 
    // NUEVO: Ya no envolvemos todo este bloque if en mutex_lista_global,
    // y solo lo bloqueamos el instante que hay que cambiar a SUSP_READY
    if (estado_actual == SUSP_BLOCK) {
        log_info(logger, "## (%d) finalizó IO y pasa a SUSP. READY", pcb_despertado->pid);  
        log_info(logger, "## (%d) Pasa del estado %s al estado SUSP. READY", pcb_despertado->pid, estado_a_string(estado_actual));
        
        // Hacemos lock solo para la escritura:
        pthread_mutex_lock(&mutex_lista_global);
        pcb_despertado->estado = SUSP_READY;
        pthread_mutex_unlock(&mutex_lista_global);

        pthread_mutex_lock(&mutex_cola_susp_ready);
        list_add(cola_susp_ready, pcb_despertado);
        pthread_mutex_unlock(&mutex_cola_susp_ready);

        ver_de_des_suspender_procesos();

    } else if (estado_actual == EXIT) {
        // El proceso ya terminó mientras estaba en IO, ignorar
        log_warning(logger, "## (%d) finalizó IO pero el proceso ya está en EXIT, ignorando", pcb_despertado->pid);
    } else {
        log_info(logger, "## (%d) finalizó IO y pasa a READY", pcb_despertado->pid);
        pasar_a_ready(pcb_despertado);
    }
 
    despachar_siguiente_en_io(io_conectada);
}

/*
void handle_io_fin(int socket, t_io_interfaz* io_conectada) {
    if (io_conectada == NULL) {
        log_error(logger, "FIN_IO recibido pero no hay IO asociada al socket");
        return;
    }
 
    t_list* datos = recibir_paquete(socket);
    int pid_terminado = *(int*) list_get(datos, 0);

    pthread_mutex_lock(&io_conectada->mutex_cola);
    t_pcb* pcb_despertado = queue_pop(io_conectada->cola_espera);
    io_conectada->ocupado = false;
    pthread_mutex_unlock(&io_conectada->mutex_cola);
 
    if (pcb_despertado == NULL || (int)pcb_despertado->pid != pid_terminado) {
        log_error(logger, "FIN_IO: PID %d no coincide con el frente de la cola", pid_terminado);
        if (pcb_despertado != NULL) {
        pthread_mutex_lock(&io_conectada->mutex_cola);
        queue_push(io_conectada->cola_espera, pcb_despertado);
        pthread_mutex_unlock(&io_conectada->mutex_cola);
        }
        list_destroy_and_destroy_elements(datos, free);
        despachar_siguiente_en_io(io_conectada);
        return;
    }
    pthread_mutex_lock(&mutex_cola_block);
    for (int i = 0; i < list_size(cola_block); i++) {
        t_pcb* p = list_get(cola_block, i);
    if (p->pid == pcb_despertado->pid) {
        list_remove(cola_block, i);
        break;
    }
    }
    pthread_mutex_unlock(&mutex_cola_block);
    
    if (pcb_despertado->io_op_pendiente == OP_IO_STDIN) {
        char* texto_ingresado = (char*) list_get(datos, 1);

    if (pcb_despertado->estado == SUSP_BLOCK) {
        // Guardar para escribir después de des-suspender
        pcb_despertado->io_stdin_buffer = malloc(pcb_despertado->io_tamanio);
        memcpy(pcb_despertado->io_stdin_buffer, texto_ingresado, pcb_despertado->io_tamanio);
        pcb_despertado->io_stdin_pendiente = true;
    } else {
        // Proceso tiene memoria, escribir ahora
        solicitar_escritura_logica_kernel_memory(
            pcb_despertado->pid,
            pcb_despertado->io_dir_logica,
            texto_ingresado,
            pcb_despertado->io_tamanio
        );
        }
    }

    list_destroy_and_destroy_elements(datos, free);
 
    pthread_mutex_lock(&mutex_lista_global);
    if (pcb_despertado->estado == SUSP_BLOCK) {
        log_info(logger, "## (%d) finalizó IO y pasa a SUSP. READY", pcb_despertado->pid);  
        log_info(logger, "## (%d) Pasa del estado %s al estado SUSP. READY", pcb_despertado->pid, estado_a_string(pcb_despertado->estado));
        pcb_despertado->estado = SUSP_READY;
        pthread_mutex_lock(&mutex_cola_susp_ready);
        list_add(cola_susp_ready, pcb_despertado);
        pthread_mutex_unlock(&mutex_cola_susp_ready);

        ver_de_des_suspender_procesos();


    } else if (pcb_despertado->estado == EXIT) {
        // El proceso ya terminó mientras estaba en IO, ignorar
        log_warning(logger, "## (%d) finalizó IO pero el proceso ya está en EXIT, ignorando", pcb_despertado->pid);
    } else {
        log_info(logger, "## (%d) finalizó IO y pasa a READY", pcb_despertado->pid);
        pasar_a_ready(pcb_despertado);
    }
    pthread_mutex_unlock(&mutex_lista_global);
 
    despachar_siguiente_en_io(io_conectada);
}
    */

// Envío de peticiones a los módulos IO
void enviar_io_sleep(int socket_io, int pid, int tiempo_ms) {
    t_paquete* p = crear_paquete(PETICION_IO_SLEEP);
    agregar_a_paquete(p, &pid,       sizeof(int));
    agregar_a_paquete(p, &tiempo_ms, sizeof(int));
    enviar_paquete(p, socket_io);
    eliminar_paquete(p);
}
 
void enviar_io_stdin(int socket_io, int pid, int tamanio) {
    t_paquete* p = crear_paquete(PETICION_IO_STDIN);
    agregar_a_paquete(p, &pid,     sizeof(int));
    agregar_a_paquete(p, &tamanio, sizeof(int));
    enviar_paquete(p, socket_io);
    eliminar_paquete(p);
}
 
void enviar_io_stdout(int socket_io, int pid, void* buffer, int tamanio) {
    t_paquete* p = crear_paquete(PETICION_IO_STDOUT);
    agregar_a_paquete(p, &pid,     sizeof(int));
    agregar_a_paquete(p, &tamanio, sizeof(int));
    agregar_a_paquete(p, buffer,   tamanio);
    enviar_paquete(p, socket_io);
    eliminar_paquete(p);
}

// Comunicación con Kernel Memory

void* solicitar_lectura_kernel_memory(int pid, uint32_t dir_fisica, int tamanio) {
    pthread_mutex_lock(&mutex_fd_km);
    
    t_paquete* p = crear_paquete(LEER_MEMORIA);
    agregar_a_paquete(p, &pid,        sizeof(int));
    agregar_a_paquete(p, &dir_fisica, sizeof(uint32_t));
    agregar_a_paquete(p, &tamanio,    sizeof(int));
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);
 
    op_code codigo = recibir_operacion(fd_kernel_memory);
    if(codigo != RESPUESTA_DE_LECTURA) {
        log_error(logger, "No se leyó correctamente.");
        pthread_mutex_unlock(&mutex_fd_km);
        return NULL;
    }
   
    t_list* respuesta = recibir_paquete(fd_kernel_memory);

    void* buffer = list_get(respuesta, 0);

    void* buffer_real = malloc(tamanio);
    memcpy(buffer_real, buffer, tamanio);
   
    list_destroy_and_destroy_elements(respuesta, free);
   
    pthread_mutex_unlock(&mutex_fd_km);
    return buffer_real;
}

void solicitar_escritura_kernel_memory(int pid, uint32_t dir_fisica, void* datos, int tamanio) {
    pthread_mutex_lock(&mutex_fd_km);
    
    t_paquete* p = crear_paquete(ESCRIBIR_MEMORIA);
    agregar_a_paquete(p, &pid,        sizeof(int));
    agregar_a_paquete(p, &dir_fisica, sizeof(uint32_t));
    agregar_a_paquete(p, &tamanio,    sizeof(int));
    agregar_a_paquete(p, datos,       tamanio);
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);

    op_code op = recibir_operacion(fd_kernel_memory);

    
    if (op != RESPUESTA_DE_ESCRITURA) {
        log_error(logger, "Error al escribir desde IO. Codigo: %d", op);
        pthread_mutex_unlock(&mutex_fd_km);
        return;
    }

    pthread_mutex_unlock(&mutex_fd_km);
}

//Para solucionar el tema del contexto desactualizado

void* solicitar_lectura_logica_kernel_memory(int pid, uint32_t dir_logica, int tamanio) {
    pthread_mutex_lock(&mutex_fd_km);

    t_paquete* p = crear_paquete(OP_LEER_MEMORIA_LOGICA);
    agregar_a_paquete(p, &pid, sizeof(int));
    agregar_a_paquete(p, &dir_logica, sizeof(uint32_t));
    agregar_a_paquete(p, &tamanio, sizeof(int));
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);

    op_code codigo = recibir_operacion(fd_kernel_memory);
    if (codigo != RESPUESTA_LECTURA_LOGICA) {
        log_error(logger, "solicitar_lectura_logica_kernel_memory: respuesta inesperada %d para PID %d", codigo, pid);
        pthread_mutex_unlock(&mutex_fd_km);
        return NULL;
    }

    t_list* respuesta = recibir_paquete(fd_kernel_memory);
    int resultado = *(int*) list_get(respuesta, 0);
    if (resultado != 0) {
        list_destroy_and_destroy_elements(respuesta, free);
        pthread_mutex_unlock(&mutex_fd_km);
        return NULL;
    }

    void* buffer_real = malloc(tamanio);
    memcpy(buffer_real, list_get(respuesta, 1), tamanio);
    list_destroy_and_destroy_elements(respuesta, free);

    pthread_mutex_unlock(&mutex_fd_km);
    return buffer_real;
}

void solicitar_escritura_logica_kernel_memory(int pid, uint32_t dir_logica, void* datos, int tamanio) {
    pthread_mutex_lock(&mutex_fd_km);

    t_paquete* p = crear_paquete(OP_ESCRIBIR_MEMORIA_LOGICA);
    agregar_a_paquete(p, &pid, sizeof(int));
    agregar_a_paquete(p, &dir_logica, sizeof(uint32_t));
    agregar_a_paquete(p, &tamanio, sizeof(int));
    agregar_a_paquete(p, datos, tamanio);
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);

    op_code codigo = recibir_operacion(fd_kernel_memory);
    if (codigo != RESPUESTA_ESCRITURA_LOGICA) {
        log_error(logger, "solicitar_escritura_logica_kernel_memory: respuesta inesperada %d para PID %d", codigo, pid);
        pthread_mutex_unlock(&mutex_fd_km);
        return;
    }

    t_list* respuesta = recibir_paquete(fd_kernel_memory);
    int resultado = *(int*) list_get(respuesta, 0);
    list_destroy_and_destroy_elements(respuesta, free);

    if (resultado != 0) {
        log_error(logger, "Kernel Memory reportó error en escritura lógica para PID %d", pid);
    }

    pthread_mutex_unlock(&mutex_fd_km);
}
