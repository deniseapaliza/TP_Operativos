#include "memory_operaciones.h"

pthread_mutex_t mutex_memoria;
 
/* ------------------------------------------------------------------ */
/* manejar_operacion                                                  */
/* ------------------------------------------------------------------ */
void manejar_operacion(int socket, op_code op) {

    log_info(logger, "Memoria recibió código de operación: %d", op);
    // TODO var. t_list* args = recibir_paquete(socket); y modificar en cada op 

    switch (op) {
        case INICIAR_ESTRUCTURAS_MEMORIA:
            op_init(socket);
            break;
        case PEDIR_CONTEXTO:
            op_enviar_contexto(socket);
            break;
        case FETCH_INSTRUCCION:
            op_fetch(socket);
            break;
        case GUARDAR_CONTEXTO:
            op_guardar_contexto(socket);
            break;
        case PEDIR_ESPACIO_LIBRE:
            op_espacio(socket);
            break;
        case LEER_MEMORIA:
            op_leer_memoria(socket);
            break;
        case ESCRIBIR_MEMORIA:
            op_escribir_memoria(socket);
            break;
        case PEDIR_STICKS:
            op_enviar_sticks(socket);
            break;
        case OP_MEM_ALLOC:
            op_mem_alloc(socket);
            break;
        case OP_MEM_FREE:
            op_mem_free(socket);
            break;
        case COMPACTAR_MEMORIA:
            op_compactar(socket);
            break;
        case SUSPENDER_PROCESO:
            op_suspender_proceso(socket);
            break;
        case DES_SUSPENDER_PROCESO:
            op_des_suspender_proceso(socket);
            break;
        case FINALIZAR_PROCESO_MEMORIA:
            op_finalizar_proceso(socket);
            break;
        /*
        case PEDIR_TABLA_SEGMENTOS:
            op_enviar_tabla_segmentos(socket);
            break;
        */
        case OBTENER_SEGMENT_MAX_SIZE:
            op_mandar_segment_max_size_a_cpu(socket);
            break;
        case OP_LEER_MEMORIA_LOGICA:
            op_lectura_logica(socket);
            break;
        case OP_ESCRIBIR_MEMORIA_LOGICA:
            op_escritura_logica(socket);
            break;

        default:
            log_warning(logger, "Operacion desconocida: %d", op);
            break;
    }
}


void op_init(int socket){
    
    t_list* valores = recibir_paquete(socket);

    //este es el orden en el que kernel pone los datos
    int* pid_ptr = list_get(valores, 0);
    char* path   = list_get(valores, 1);

    int pid = *pid_ptr;

    log_info(logger, "## Memoria: Inicializando PID %d con path %s", pid, path);

    iniciar_proceso(pid, path);

    
    list_destroy_and_destroy_elements(valores, free);
}


void op_fetch(int socket) {
    // 1. Recibir los parámetros del pedido (PID y PC)
    t_list* args = recibir_paquete(socket); 
    if (args == NULL) {
        log_error(logger, "Error al recibir el paquete de petición FETCH");
        return;
    }

    int pid = *(int*)list_get(args, 0); 
    int pc = *(int*)list_get(args, 1); 
    list_destroy_and_destroy_elements(args, free); 
    
    // Nos faltaba el delay as
    int delay = config_get_int_value(config, "INSTRUCTION_DELAY");
    usleep(delay * 1000);

    log_debug(logger, "DEBUG: Recibí pedido de FETCH. PID: %d, PC: %d", pid, pc);


    char* instr = obtener_instruccion(pid, pc);

    if (instr == NULL) {
        log_info(logger, "PID %d - PC %d: no hay instrucción (NO_HAY_INSTRUCCION)", pid, pc);

        t_paquete *paquete_err = crear_paquete(NO_HAY_INSTRUCCION);
        enviar_paquete(paquete_err, socket);
        eliminar_paquete(paquete_err);
        return;
    }
    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instr);

    t_paquete *paquete_respuesta = crear_paquete(FETCH_INSTRUCCION);

    if (strcmp(instr, "EXIT") == 0) {
        agregar_a_paquete(paquete_respuesta, "EXIT", strlen("EXIT") + 1);
    } else {
        agregar_a_paquete(paquete_respuesta, instr, strlen(instr) + 1);   // +1 para incluir '\0'
    }

    enviar_paquete(paquete_respuesta, socket);
    eliminar_paquete(paquete_respuesta);

    free(instr);
}



void op_enviar_contexto(int socket) {
    int pid = recibir_pid(socket);

    log_info(logger, "Memoria recibió pedido de contexto para PID: %d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);

    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "Error: PID %d no encontrado al pedir contexto", pid);
        return;
    }
    
    t_paquete* paquete = crear_paquete(CONTEXTO);
    agregar_a_paquete(paquete, &(p->contexto.pid), sizeof(int));
    agregar_a_paquete(paquete, &(p->contexto.PC), sizeof(uint32_t));
    agregar_a_paquete(paquete, &(p->contexto.registros), sizeof(t_registros));

    int cant_segmentos = list_size(p->contexto.tabla_de_segmentos);
    agregar_a_paquete(paquete, &cant_segmentos, sizeof(int));

    for(int i = 0; i < cant_segmentos; i++){
        t_segmento* seg = list_get(p->contexto.tabla_de_segmentos, i);
        agregar_a_paquete(paquete, &(seg->id_segmento), sizeof(int));
        agregar_a_paquete(paquete, &(seg->base), sizeof(int));
        agregar_a_paquete(paquete, &(seg->limite), sizeof(int));
    }

    pthread_mutex_unlock(&mutex_procesos);
   
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Contexto enviado a CPU", pid);
}


void op_guardar_contexto(int socket) {
    t_list* args = recibir_paquete(socket);
    
    if (args == NULL || list_size(args) == 0) {
        log_error(logger, "Error al recibir contexto para guardar");
        return;
    }

    int indice = 0;
    
    t_contexto ctx;
    ctx.pid = *(int *)list_get(args, indice++);
    ctx.PC = *(uint32_t *)list_get(args, indice++);
    ctx.registros = *(t_registros *)list_get(args, indice++);
    
    int cant_seg = *(int *)list_get(args, indice++);
    ctx.tabla_de_segmentos = list_create();
    for (int i = 0; i < cant_seg; ++i) {
        t_segmento *seg = malloc(sizeof(t_segmento));
        *seg = *(t_segmento *)list_get(args, indice++);
        list_add(ctx.tabla_de_segmentos, seg);
    }

    log_debug(logger, "DEBUG GUARDAR: Recibí PID: %d, PC: %d, AX: %d", ctx.pid, ctx.PC, ctx.registros.AX);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(ctx.pid);

    if (p != NULL) {
        p->contexto.PC = ctx.PC;
        p->contexto.registros = ctx.registros;
    
        log_info(logger, "## PID: %d - Contexto guardado correctamente", ctx.pid);
    } else {
        log_error(logger, "Error: intentando guardar contexto de PID inexistente: %d", ctx.pid);
    }
    pthread_mutex_unlock(&mutex_procesos);

    list_destroy_and_destroy_elements(ctx.tabla_de_segmentos, free);
    list_destroy_and_destroy_elements(args, free);
}



void op_espacio(int socket) {
    int espacio = obtener_memoria_libre();

    send(socket, &espacio, sizeof(int), 0);
}

// ==========================================
//  FUNCIONES DE Proceso
// ==========================================

void op_suspender_proceso(int socket) {
    
    //mapa_bloques_swap=calloc(km_swap_total_blocks, sizeof(int));
    //mapa_swap= list_create();

    
    log_info(logger, "## Memoria: Solicitud de suspensión recibida para PID %d", pid);
    
    if(mapa_bloques_swap[num_bloque]==1) {
        log_error(logger, "Se intentó sobreescribir información relevante del swap file.");
        exit(EXIT_FAILURE);
    }


    op_code codigo = ESCRITURA_SWAP;
    send(socket, &codigo, sizeof(op_code), 0);
    send(socket, &num_bloque, sizeof(int), 0); //VER DE DONDE
    send(socket, &contenido, sizeof(void*), 0); //VER DE DONDE


    op_code codigo_rta;
    recv(fd_swap, &codigo_rta, sizeof(op_code), 0);
    
    if(codigo_rta != ESCRITURA_EXITOSA) {
        log_error(logger, "No se realizó la escritura");
        exit(EXIT_FAILURE);
    }

    mapa_bloques_swap[num_bloque]=1;

    
    
    

    /*
    int pid = recibir_pid(socket);


    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);

    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "No se encontró el PID %d para suspender", pid);
        return;
    }

    t_list* segmentos_a_migrar = list_create();
    
    for (int i = 0; i < list_size(p->contexto.tabla_de_segmentos); i++) {
        t_segmento* seg_original = list_get(p->contexto.tabla_de_segmentos, i);
        t_segmento* seg_clon = malloc(sizeof(t_segmento));
        seg_clon->id_segmento = seg_original->id_segmento;
        seg_clon->base = seg_original->base;
        seg_clon->limite = seg_original->limite;
        list_add(segmentos_a_migrar, seg_clon);
    }
    pthread_mutex_unlock(&mutex_procesos);

    // Iteramos sobre los segmentos clonados
    for (int i = 0; i < list_size(segmentos_a_migrar); i++) {
        t_segmento* seg = list_get(segmentos_a_migrar, i);

        log_info(logger, "Procesando segmento %d del PID %d para enviar a SWAP", seg->id_segmento, pid);
    
        void* contenido = leer_fisico((uint32_t)seg->base, seg->limite);
        if (contenido != NULL) {
            enviar_segmento_a_swap(pid, seg->id_segmento, contenido, seg->limite);
            //free(contenido); // Ya viajó por la red, limpiamos la RAM de KM
            //no hace falta siempre se libera al final, entre o no al if
        }
        
        eliminar_segmento(pid, seg->id_segmento);
        
        free(contenido); 
    }

    list_destroy_and_destroy_elements(segmentos_a_migrar, free);

    log_info(logger, "## PID: %d - Suspendido y Memoria Principal Liberada", pid);
    */
}

void op_des_suspender_proceso(int socket_scheduler) {
    //mapa_bloques_swap=calloc(km_swap_total_blocks, sizeof(int));
    //mapa_swap= list_create();

    log_info(logger, "## Memoria: Solicitud de suspensión recibida para PID %d", pid);

    op_code codigo = ESCRITURA_SWAP;
    send(socket, &codigo, sizeof(op_code), 0);
    send(socket, &num_bloque, sizeof(int), 0); //VER DE DONDE
    send(socket, &contenido, sizeof(void*), 0); //VER DE DONDE

    op_code codigo_rta;
    recv(fd_swap, &codigo_rta, sizeof(op_code), 0);
    
    if(codigo_rta != ESCRITURA_EXITOSA) {
        log_error(logger, "No se realizó la escritura");
        exit(EXIT_FAILURE);
        
    }

    /*
    int pid = recibir_pid(socket_scheduler);

    if (fd_swap <= 0) {
        log_error(logger, "No se puede des-suspender PID %d: SWAP no conectado", pid);
        int rechazo = 0;
        send(socket_scheduler, &rechazo, sizeof(int), 0);
        return;
    }

    log_info(logger, "## Evaluando des-suspensión para PID %d", pid);

    // --- Pedido a SWAP usando paquete tipado ---
    t_paquete* p = crear_paquete(LECTURA_SWAP);
    agregar_a_paquete(p, &pid, sizeof(int));
    enviar_paquete(p, fd_swap);
    eliminar_paquete(p);

    t_list* datos_swap = recibir_paquete(fd_swap);
    if (datos_swap == NULL) {
        log_error(logger, "## Se perdió la conexión con SWAP al des-suspender PID %d", pid);
        int rechazo = 0;
        send(socket_scheduler, &rechazo, sizeof(int), 0);
        return;
    }

    // Convención de armado del paquete (debe coincidir con lo que mande SWAP):
    // [0] cant_segmentos
    // luego, por cada segmento: [id_segmento][tamanio][contenido]
    int indice = 0;
    int cant_segmentos = *(int*) list_get(datos_swap, indice++);

    if (cant_segmentos <= 0) {
        int rechazo = 0;
        send(socket_scheduler, &rechazo, sizeof(int), 0);
        list_destroy_and_destroy_elements(datos_swap, free);
        return;
    }

    t_list* segmentos_recuperados = list_create();
    int tamanio_total_necesitado = 0;

    for (int i = 0; i < cant_segmentos; i++) {
        t_segmento_swap* seg = malloc(sizeof(t_segmento_swap));

        seg->id_segmento = *(int*)   list_get(datos_swap, indice++);
        seg->tamanio     = *(int*)   list_get(datos_swap, indice++);

        void* contenido_origen = list_get(datos_swap, indice++);
        seg->contenido = malloc(seg->tamanio);
        memcpy(seg->contenido, contenido_origen, seg->tamanio);

        tamanio_total_necesitado += seg->tamanio;
        list_add(segmentos_recuperados, seg);
    }

    list_destroy_and_destroy_elements(datos_swap, free);

    int total_libre = obtener_memoria_libre();
    if (total_libre < tamanio_total_necesitado) {
        log_info(logger, "No hay espacio suficiente para des-suspender PID %d (Faltan bytes)", pid);
        int rechazo = 0;
        send(socket_scheduler, &rechazo, sizeof(int), 0);
        for (int i = 0; i < list_size(segmentos_recuperados); i++) {
            t_segmento_swap* s = list_get(segmentos_recuperados, i);
            free(s->contenido);
        }
        list_destroy_and_destroy_elements(segmentos_recuperados, free);
        return;
    }

    log_info(logger, "Espacio suficiente. Restaurando PID %d desde SWAP...", pid);

    for (int i = 0; i < list_size(segmentos_recuperados); i++) {
        t_segmento_swap* seg = list_get(segmentos_recuperados, i);
        int resultado = crear_segmento(pid, seg->id_segmento, seg->tamanio);

        if (resultado == -2) {
            log_warning(logger, "Falló restauración del PID %d. Revirtiendo segmentos ya creados.", pid);

            // rollback de segmentos creados anteriormente
            for (int k = 0; k < i; k++) {
                t_segmento_swap* creado = list_get(segmentos_recuperados, k);
                eliminar_segmento(pid, creado->id_segmento);
            }

            // liberar buffers pendientes
            for (int j = i; j < list_size(segmentos_recuperados); j++) {
                t_segmento_swap* s = list_get(segmentos_recuperados, j);
                free(s->contenido);
            }

            list_destroy_and_destroy_elements(segmentos_recuperados, free);
            int rechazo = 0;
            send(socket_scheduler, &rechazo, sizeof(int), 0);
            return;
        }

        pthread_mutex_lock(&mutex_procesos);
        t_proceso_memoria* proceso = buscar_proceso(pid);
        t_segmento* seg_real = buscar_segmento(proceso, seg->id_segmento);
        int base_fisica = seg_real->base;
        pthread_mutex_unlock(&mutex_procesos);

        escribir_fisico((uint32_t) base_fisica, seg->contenido, seg->tamanio);
        free(seg->contenido);
    }

    list_destroy_and_destroy_elements(segmentos_recuperados, free);

    log_info(logger, "## PID: %d - Restaurado exitosamente. Segmentos re-creados.", pid);
    int aceptado = 1;
    send(socket_scheduler, &aceptado, sizeof(int), 0);
    */
}

void op_finalizar_proceso(int socket) {
    int pid = recibir_pid(socket);

    finalizar_proceso(pid);

    int ok = 1;
    send(socket, &ok, sizeof(int), 0);
}

// ==========================================
//  FUNCIONES DE PARA STICKS
// ==========================================

void op_leer_memoria(int socket) {
    log_debug(logger, "ENTRE A OP_LEER_MEMORIA");//DEBUG

    t_list* args   = recibir_paquete(socket);
    int pid             = *(int*) list_get(args, 0);
    uint32_t dir_fisica = *(uint32_t*) list_get(args, 1);
    int tamanio         = *(int*) list_get(args, 2);
    list_destroy_and_destroy_elements(args, free);


    log_info(logger, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica, tamanio);

    void* buffer = leer_fisico((uint32_t)dir_fisica, tamanio);

    log_info(logger,"Resultado leer_fisico=%p dir=%u tam=%d",buffer,dir_fisica,tamanio);//DEBUG
    if(buffer == NULL){
        log_error(logger, "Falló lectura física");
        return;
    }
    //send(socket, &tamanio, sizeof(int), 0);
    //send(socket, buffer, tamanio, 0);
    t_paquete* respuesta = crear_paquete(RESPUESTA_DE_LECTURA);

    agregar_a_paquete(respuesta, buffer, tamanio);
    enviar_paquete(respuesta, socket);
    eliminar_paquete(respuesta);
    free(buffer);
}

void op_escribir_memoria(int socket) {
    t_list* args   = recibir_paquete(socket);
    int pid             = *(int*) list_get(args, 0);
    uint32_t dir_fisica = *(uint32_t*) list_get(args, 1);
    int tamanio         = *(int*) list_get(args, 2);
    void* datos         =         list_get(args, 3);

    log_info(logger, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica, tamanio);

    escribir_fisico((uint32_t)dir_fisica, datos, tamanio);
    list_destroy_and_destroy_elements(args, free);
    
    op_code cod = RESPUESTA_DE_ESCRITURA;
    send(socket, &cod, sizeof(op_code), 0);
    //t_paquete* respuesta = crear_paquete(RESPUESTA_DE_ESCRITURA);
    //enviar_paquete(respuesta, socket);
    //eliminar_paquete(respuesta);
}


void op_enviar_sticks(int socket) {

    t_paquete* paquete = crear_paquete(RESPUESTA_STICKS);

    pthread_mutex_lock(&mutex_sticks);

    // ==========================================
    // ENVIAMOS CANTIDAD
    // ========================================== 
    int cant = list_size(lista_sticks_disponibles);

    agregar_a_paquete(paquete, &cant, sizeof(int));

    // ==========================================
    // ENVIAMOS IP Y PUERTO DE CADA STICK
    // ==========================================
    for(int i = 0; i < cant; i++) {

        t_info_stick* s = list_get(lista_sticks_disponibles, i);

        agregar_a_paquete(paquete, s->ip, strlen(s->ip) + 1);

        agregar_a_paquete(paquete, s->puerto, strlen(s->puerto) + 1);
        agregar_a_paquete(paquete, &(s->tamanio), sizeof(int));
    }

    pthread_mutex_unlock(&mutex_sticks);

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);

    log_info(logger, "Lista de memory sticks enviada");
}


// ==========================================
//  FUNCIONES DE PARA MEMORIA
// ==========================================

void op_mem_alloc(int socket) {
    t_list* args = recibir_paquete(socket);
    int pid     = *(int*) list_get(args, 0);
    int id_seg  = *(int*) list_get(args, 1);
    int tamanio = *(int*) list_get(args, 2);
    list_destroy_and_destroy_elements(args, free);

    int resultado = crear_segmento(pid, id_seg, tamanio);
    send(socket, &resultado, sizeof(int), 0);

    log_info(logger, "## PID: %d - MEM_ALLOC seg=%d tam=%d resultado=%d",
             pid, id_seg, tamanio, resultado);
}

void op_mem_free(int socket) {
    t_list* args = recibir_paquete(socket);
    int pid    = *(int*) list_get(args, 0);
    int id_seg = *(int*) list_get(args, 1);
    list_destroy_and_destroy_elements(args, free);

    int resultado = eliminar_segmento(pid, id_seg);
    send(socket, &resultado, sizeof(int), 0);

    log_info(logger, "## PID: %d - MEM_FREE seg=%d resultado=%d", pid, id_seg, resultado);
}


// ==========================================
//  FUNCIONES DE SWAP
// ==========================================
void enviar_segmento_a_swap(int pid, int id_segmento, void* contenido, int limite) {
    if (fd_swap <= 0) {
        log_error(logger, "No hay módulo SWAP conectado");
        return;
    }

    t_paquete* paquete = crear_paquete(ESCRITURA_SWAP); 
    
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &id_segmento, sizeof(int));
    agregar_a_paquete(paquete, &limite, sizeof(int));
    agregar_a_paquete(paquete, contenido, limite);
    
    enviar_paquete(paquete, fd_swap);
    eliminar_paquete(paquete);
    
    int confirmacion;
    recv(fd_swap, &confirmacion, sizeof(int), MSG_WAITALL);
    
    log_info(logger, "Segmento %d del PID %d respaldado en SWAP", id_segmento, pid);

    //send(fd_kernel_scheduler, &codigo, sizeof(op_code), 0); que codigo???
}

void op_compactar(int socket) {
    // Todas las CPUs ya fueron desalojadas por el Scheduler antes de llegar acá
    // ── Fase 1: registrar qué segmentos se mueven y leer sus datos ───────────
    t_list* movs = list_create();

    pthread_mutex_lock(&mutex_procesos);
    pthread_mutex_lock(&mutex_huecos);
    int cursor = 0;
    for (int i = 0; i < list_size(procesos); i++) {
        t_proceso_memoria* p = list_get(procesos, i);
        for (int j = 0; j < list_size(p->contexto.tabla_de_segmentos); j++) {
            t_segmento* s = list_get(p->contexto.tabla_de_segmentos, j);
            if (s->base != cursor) {   // sólo si realmente se mueve
                t_mov* m = malloc(sizeof(t_mov));
                m->old_base = s->base;
                m->new_base = cursor;
                m->size     = s->limite;
                m->data     = NULL;
                list_add(movs, m);
            }
            cursor += s->limite;
        }
    }
    // Leer datos ANTES de actualizar tablas
    for (int i = 0; i < list_size(movs); i++) {
        t_mov* m = list_get(movs, i);
        m->data = leer_fisico((uint32_t)m->old_base, m->size);
    }

    // ── Fase 2: actualizar tablas de segmentos y huecos ──────────────────────
    compactar_memoria();   // la función existente que ya actualiza bases y huecos

    // ── Fase 3: escribir datos en las nuevas posiciones ──────────────────────
    for (int i = 0; i < list_size(movs); i++) {
        t_mov* m = list_get(movs, i);
        if (m->data) {
            escribir_fisico((uint32_t)m->new_base, m->data, m->size);
            free(m->data);
        }
        free(m);
    }
    list_destroy(movs);

    int delay = config_get_int_value(config, "COMPACTION_DELAY");
    usleep(delay * 1000);

    pthread_mutex_unlock(&mutex_huecos);
    pthread_mutex_unlock(&mutex_procesos);

    int ok = 1;
    send(socket, &ok, sizeof(int), 0);
}

/*
void op_enviar_tabla_segmentos(int socket) {
    t_list* args = recibir_paquete(socket);
    int pid = *(int*) list_get(args, 0);
    list_destroy_and_destroy_elements(args, free);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);

    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "op_enviar_tabla_segmentos: PID %d no encontrado", pid);
        // mandar cantidad 0 para que la CPU sepa que falló
        op_code cod = RESPUESTA_TABLA_SEGS;
        send(socket, &cod, sizeof(op_code), 0);
        int cero = 0;
        send(socket, &cero, sizeof(int), 0);
        return;
    }

    int cantidad = list_size(p->tabla_segmentos);
    op_code cod = RESPUESTA_TABLA_SEGS;
    send(socket, &cod,      sizeof(op_code), 0);
    send(socket, &cantidad, sizeof(int),     0);

   for (int i = 0; i < cantidad; i++) {
        t_segmento* seg = list_get(p->tabla_segmentos, i);
        send(socket, seg, sizeof(t_segmento), 0);
    }


    pthread_mutex_unlock(&mutex_procesos);
    log_info(logger, "## PID: %d - Tabla de segmentos enviada (%d segs)", pid, cantidad);
}
*/

void op_mandar_segment_max_size_a_cpu(int socket) {
    //t_list* args = recibir_paquete(socket);
    int max_segment_size = config_get_int_value(config, "SEGMENT_MAX_SIZE");
    send(socket, &max_segment_size, sizeof(int), 0); 
}

//Auxiliares
int recibir_pid(int socket){
    t_list* args = recibir_paquete(socket);
    int pid = *(int*) list_get(args, 0);
    list_destroy_and_destroy_elements(args, free);
    return pid;
}

int obtener_memoria_libre(){
    pthread_mutex_lock(&mutex_huecos);

    int libre = 0;
    for(int i = 0; i < list_size(huecos_libres); i++){
        t_hueco* h = list_get(huecos_libres, i);
        libre += h->tamanio;
    }

    pthread_mutex_unlock(&mutex_huecos);
    return libre;
}

uint32_t traducir_logica_a_fisica_km(t_list* tabla, uint32_t dir_logica) {
    int max_size = config_get_int_value(config, "SEGMENT_MAX_SIZE");
    int num_segmento  = dir_logica / max_size;
    int desplazamiento = dir_logica % max_size;

    for (int i = 0; i < list_size(tabla); i++) {
        t_segmento* seg = list_get(tabla, i);
        if (seg->id_segmento == num_segmento) {
            if (desplazamiento < seg->limite)
                return seg->base + desplazamiento;
            else
                return UINT32_MAX;
        }
    }
    return UINT32_MAX;
}

void op_lectura_logica(int socket) {
    t_list* datos = recibir_paquete(socket);
    int pid = *(int*)list_get(datos, 0);
    uint32_t dir_logica = *(uint32_t*) list_get(datos, 1);
    int tamanio = *(int*)list_get(datos, 2);
    list_destroy_and_destroy_elements(datos, free);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);
    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "manejar_lectura_logica: PID %d no encontrado", pid);
        t_paquete* resp = crear_paquete(RESPUESTA_LECTURA_LOGICA);
        int error = -1;
        agregar_a_paquete(resp, &error, sizeof(int));
        enviar_paquete(resp, socket);
        eliminar_paquete(resp);
        return;
    }

    uint32_t dir_fisica = traducir_logica_a_fisica_km(p->contexto.tabla_de_segmentos, dir_logica);
    pthread_mutex_unlock(&mutex_procesos);

    if (dir_fisica == UINT32_MAX) {
        log_error(logger, "manejar_lectura_logica: PID %d segfault en dir_logica %d", pid, dir_logica);
        t_paquete* resp = crear_paquete(RESPUESTA_LECTURA_LOGICA);
        int error = -1;
        agregar_a_paquete(resp, &error, sizeof(int));
        enviar_paquete(resp, socket);
        eliminar_paquete(resp);
        return;
    }

    log_info(logger, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica, tamanio);

    void* buffer = leer_fisico(dir_fisica, tamanio);

    t_paquete* resp = crear_paquete(RESPUESTA_LECTURA_LOGICA);
    int ok = 0;
    agregar_a_paquete(resp, &ok, sizeof(int));
    agregar_a_paquete(resp, buffer, tamanio);
    enviar_paquete(resp, socket);
    eliminar_paquete(resp);
    free(buffer);
}

void op_escritura_logica(int socket) {
    t_list* datos = recibir_paquete(socket);
    int pid = *(int*)list_get(datos, 0);
    uint32_t dir_logica  = *(uint32_t*) list_get(datos, 1);
    int tamanio = *(int*) list_get(datos, 2);
    void* datos_a_escribir = malloc(tamanio);
    memcpy(datos_a_escribir, list_get(datos, 3), tamanio);
    list_destroy_and_destroy_elements(datos, free);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);
    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "manejar_escritura_logica: PID %d no encontrado", pid);
        t_paquete* resp = crear_paquete(RESPUESTA_ESCRITURA_LOGICA);
        int error = -1;
        agregar_a_paquete(resp, &error, sizeof(int));
        enviar_paquete(resp, socket);
        eliminar_paquete(resp);
        free(datos_a_escribir);
        return;
    }

    uint32_t dir_fisica = traducir_logica_a_fisica_km(p->contexto.tabla_de_segmentos, dir_logica);
    pthread_mutex_unlock(&mutex_procesos);

    if (dir_fisica == UINT32_MAX) {
        log_error(logger, "manejar_escritura_logica: PID %d segfault en dir_logica %d", pid, dir_logica);
        t_paquete* resp = crear_paquete(RESPUESTA_ESCRITURA_LOGICA);
        int error = -1;
        agregar_a_paquete(resp, &error, sizeof(int));
        enviar_paquete(resp, socket);
        eliminar_paquete(resp);
        free(datos_a_escribir);
        return;
    }

    log_info(logger, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica, tamanio);

    escribir_fisico(dir_fisica, datos_a_escribir, tamanio);
    free(datos_a_escribir);

    t_paquete* resp = crear_paquete(RESPUESTA_ESCRITURA_LOGICA);
    int ok = 0;
    agregar_a_paquete(resp, &ok, sizeof(int));
    enviar_paquete(resp, socket);
    eliminar_paquete(resp);
}
