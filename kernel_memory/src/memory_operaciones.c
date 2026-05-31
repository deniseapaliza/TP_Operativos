#include "memory_operaciones.h"

pthread_mutex_t mutex_memoria;
 
/* ------------------------------------------------------------------ */
/* manejar_operacion                                                  */
/* ------------------------------------------------------------------ */
void manejar_operacion(int socket, op_code op) {
 
    log_info(logger, "Memoria recibió código de operación: %d", op);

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
            //op_suspender_proceso(socket);
            break;
        case DES_SUSPENDER_PROCESO:
            //op_des_suspender_proceso(socket);
            break;
        case FINALIZAR_PROCESO_MEMORIA:
            op_finalizar_proceso(socket);
            break;
        case PEDIR_TABLA_SEGMENTOS:
            op_enviar_tabla_segmentos(socket);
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

    log_info(logger, "DEBUG: Recibí pedido de FETCH. PID: %d, PC: %d", pid, pc);

    // 2. Obtener la instrucción del proceso
    char* instr = obtener_instruccion(pid, pc);
    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instr);

    // 3. Empaquetar la instrucción y enviarla de vuelta
    t_paquete* paquete_respuesta = crear_paquete(FETCH_INSTRUCCION);
    
    // Mandamos strlen + 1 para incluir el '\0' del final del string
    agregar_a_paquete(paquete_respuesta, instr, strlen(instr) + 1);
    
    enviar_paquete(paquete_respuesta, socket);
    eliminar_paquete(paquete_respuesta);

    free(instr);
}

/*void op_fetch(int socket) {
    t_list* args = recibir_paquete(socket);

    int pid = *(int*)list_get(args, 0);
    int pc  = *(int*)list_get(args, 1);
    list_destroy_and_destroy_elements(args, free);

    log_info(logger, "DEBUG: Recibí pedido de FETCH. PID: %d, PC: %d", pid, pc);

    char* instr = obtener_instruccion(pid, pc);
    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instr);

    int size = strlen(instr) + 1;
    send(socket, &size, sizeof(int), 0);
    send(socket, instr, size, 0);

    free(instr);
}*/

void op_enviar_contexto(int socket) {
    t_list* args = recibir_paquete(socket);

    int* pid_ptr = list_get(args, 0);
    int pid = *pid_ptr;

    list_destroy_and_destroy_elements(args, free);

    log_info(logger, "Memoria recibió pedido de contexto para PID: %d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);

    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "Error: PID %d no encontrado al pedir contexto", pid);
        return;
    }

    t_contexto copia = p->contexto;
    pthread_mutex_unlock(&mutex_procesos);
   
    send(socket, &copia, sizeof(t_contexto), 0);
    //t_paquete* paquete = crear_paquete(PEDIR_CONTEXTO);
    //agregar_a_paquete(paquete, &copia, sizeof(t_contexto));
    //enviar_paquete(paquete, socket);
    //eliminar_paquete(paquete);
    log_info(logger, "## PID: %d - Contexto enviado a CPU", pid);
}

void op_guardar_contexto(int socket) {
    t_list* args = recibir_paquete(socket);
    
    if (args == NULL || list_size(args) == 0) {
        log_error(logger, "Error al recibir contexto para guardar");
        return;
    }
        
    t_contexto* ctx_ptr = (t_contexto*) list_get(args, 0);
    t_contexto ctx = *ctx_ptr;  // copiamos antes de destruir

    log_info(logger, "DEBUG GUARDAR: Recibí PID: %d, PC: %d, AX: %d, BX: %d", ctx.pid, ctx.PC, ctx.registros.AX, ctx.registros.BX);
    log_info(logger, "DEBUG: sizeof(t_contexto) es %ld", (long)sizeof(t_contexto));

    list_destroy_and_destroy_elements(args, free);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(ctx.pid);

    if (p != NULL) {
        p->contexto = ctx;
        pthread_mutex_unlock(&mutex_procesos);
        log_info(logger, "## PID: %d - Contexto guardado correctamente", ctx.pid);
    } else {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "Error: intentando guardar contexto de PID inexistente: %d", ctx.pid);
    }
}

void op_espacio(int socket) {
    pthread_mutex_lock(&mutex_huecos);
    int espacio = 0;
    for (int i = 0; i < list_size(huecos_libres); i++) {
        t_hueco* h = list_get(huecos_libres, i);
        espacio += h->tamanio;
    }
    pthread_mutex_unlock(&mutex_huecos);
    send(socket, &espacio, sizeof(int), 0);
}

// op_espacio  (mock check 2)
/*void op_leer_memoria(int socket){
    t_list* args = recibir_paquete(socket);
    // por ahora ignoramos pid, dir_logica y tamanio — es mock
    list_destroy_and_destroy_elements(args, free);

    // recibir_buffer espera: int tamanio + void* datos
    // mandamos 1 byte de mock
    int tamanio = 1;
    char dato_mock = 0;
    send(socket, &tamanio, sizeof(int), 0);
    send(socket, &dato_mock, tamanio, 0);
    log_info(logger, "## Lectura de memoria (mock)");
}
*/
void op_leer_memoria(int socket) {
    t_list* args   = recibir_paquete(socket);
    int pid        = *(int*) list_get(args, 0);
    int dir_logica = *(int*) list_get(args, 1);
    int tamanio    = *(int*) list_get(args, 2);
    list_destroy_and_destroy_elements(args, free);

    int dir_fisica;
    if (traducir_dir_logica(pid, dir_logica, tamanio, &dir_fisica) != 0) {
        int zero = 0;
        send(socket, &zero, sizeof(int), 0);
        return;
    }

    log_info(logger, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d",
             pid, dir_fisica, tamanio);

    void* buffer = malloc(tamanio);
    int leidos   = 0;

    while (leidos < tamanio) {
        int base_stick;
        t_info_stick* stick = obtener_stick_para_dir(dir_fisica + leidos, &base_stick);
        if (!stick) break;

        int dir_local  = (dir_fisica + leidos) - base_stick;
        int disponible = stick->tamanio - dir_local;
        int a_leer     = (tamanio - leidos < disponible) ? tamanio - leidos : disponible;

        void* chunk = leer_de_stick(stick, dir_local, a_leer);
        if (chunk) {
            memcpy((char*)buffer + leidos, chunk, a_leer);
            free(chunk);
        }
        leidos += a_leer;
    }

    send(socket, &tamanio, sizeof(int), 0);
    send(socket, buffer,   tamanio,     0);
    free(buffer);
}
/*
void op_escribir_memoria(int socket) {
    int ok = 1;
    send(socket, &ok, sizeof(int), 0);
    log_info(logger, "## Escritura de memoria (mock)");
}*/
void op_escribir_memoria(int socket) {
    t_list* args   = recibir_paquete(socket);
    int pid        = *(int*) list_get(args, 0);
    int dir_logica = *(int*) list_get(args, 1);
    int tamanio    = *(int*) list_get(args, 2);
    void* datos    =         list_get(args, 3);

    int dir_fisica;
    if (traducir_dir_logica(pid, dir_logica, tamanio, &dir_fisica) != 0) {
        list_destroy_and_destroy_elements(args, free);
        int err = -1;
        send(socket, &err, sizeof(int), 0);
        return;
    }

    log_info(logger, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica, tamanio);

    int escritos = 0;

    while (escritos < tamanio) {
        int base_stick;
        t_info_stick* stick = obtener_stick_para_dir(dir_fisica + escritos, &base_stick);
        if (!stick) break;

        int dir_local  = (dir_fisica + escritos) - base_stick;
        int disponible = stick->tamanio - dir_local;
        int a_escribir = (tamanio - escritos < disponible) ? tamanio - escritos : disponible;

        escribir_en_stick(stick, dir_local, (char*)datos + escritos, a_escribir);
        escritos += a_escribir;
    }

    list_destroy_and_destroy_elements(args, free);
    int ok = RESP_OK;
    send(socket, &ok, sizeof(int), 0);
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
    }

    pthread_mutex_unlock(&mutex_sticks);

    enviar_paquete(paquete, socket);

    eliminar_paquete(paquete);

    log_info(logger, "Lista de memory sticks enviada");
}
/*
void op_suspender_proceso(int socket) {
    t_list* args = recibir_paquete(socket);
    int pid = *(int*) list_get(args, 0);
    list_destroy_and_destroy_elements(args, free);

    log_info(logger, "## Memoria: Solicitud de suspensión recibida para PID %d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);

    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "No se encontró el PID %d para suspender", pid);
        return;
    }

    t_list* segmentos_a_migrar = list_create();
    
    for (int i = 0; i < list_size(p->tabla_segmentos); i++) {
        t_segmento* seg_original = list_get(p->tabla_segmentos, i);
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
    
        void* contenido = leer_de_stick(seg->base, seg->limite);
        if (contenido != NULL) {
            enviar_segmento_a_swap(pid, seg->id_segmento, contenido, seg->limite);
            free(contenido); // Ya viajó por la red, limpiamos la RAM de KM
        }
        
        eliminar_segmento(pid, seg->id_segmento);
        
        free(contenido); 
    }

    list_destroy_and_destroy_elements(segmentos_a_migrar, free);

    log_info(logger, "## PID: %d - Suspendido y Memoria Principal Liberada", pid);
}

void op_des_suspender_proceso(int socket_scheduler) {
    t_list* args = recibir_paquete(socket_scheduler);
    int pid = *(int*)list_get(args, 0);
    list_destroy_and_destroy_elements(args, free);

    log_info(logger, "## Evaluando des-suspensión para PID %d", pid);

    op_code op = TRAER_DE_SWAP;
    send(fd_swap, &op, sizeof(op_code), 0);
    send(fd_swap, &pid, sizeof(int), 0);
    
    int cant_segmentos;
    recv(fd_swap, &cant_segmentos, sizeof(int), MSG_WAITALL);

    if(cant_segmentos <= 0) {
        int rechazo = 0;
        send(socket_scheduler, &rechazo, sizeof(int), 0);
        return;
    }

    t_list* segmentos_recuperados = list_create();
    int tamanio_total_necesitado = 0;

    for(int i = 0; i < cant_segmentos; i++) {
        t_segmento_swap* seg = malloc(sizeof(t_segmento_swap));
        recv(fd_swap, &(seg->id_segmento), sizeof(int), MSG_WAITALL);
        recv(fd_swap, &(seg->tamanio), sizeof(int), MSG_WAITALL);
        
        seg->contenido = malloc(seg->tamanio);
        recv(fd_swap, seg->contenido, seg->tamanio, MSG_WAITALL); // Los bytes crudos

        tamanio_total_necesitado += seg->tamanio;
        list_add(segmentos_recuperados, seg);
    }

    pthread_mutex_lock(&mutex_huecos);
    int total_libre = 0;
    for (int i = 0; i < list_size(huecos_libres); i++) {
        t_hueco* h = list_get(huecos_libres, i);
        total_libre += h->tamanio;
    }
    pthread_mutex_unlock(&mutex_huecos);

    if (total_libre < tamanio_total_necesitado) {
        log_info(logger, "No hay espacio suficiente para des-suspender PID %d (Faltan bytes)", pid);
        int rechazo = 0;
        send(socket_scheduler, &rechazo, sizeof(int), 0);
        
        for(int i=0; i<list_size(segmentos_recuperados); i++){
            t_segmento_swap* s = list_get(segmentos_recuperados, i);
            free(s->contenido);
        }
        list_destroy_and_destroy_elements(segmentos_recuperados, free);
        return;
    }

    log_info(logger, "Espacio suficiente. Restaurando PID %d desde SWAP...", pid);
    
    for(int i = 0; i < list_size(segmentos_recuperados); i++) {
        t_segmento_swap* seg = list_get(segmentos_recuperados, i);
        
        int resultado = crear_segmento(pid, seg->id_segmento, seg->tamanio);
        
        if (resultado == -2) {
            // Entramos acá si el espacio total alcanza, pero está fragmentado.
            // Para no meternos en un lío de concurrencia frenando CPUs desde acá,
            // simplemente pateamos la pelota devolviendo 0. 
            // ¡En la próxima compactación que haga el Scheduler volverá a intentar entrar y pasará limpio!
            int rechazo = 0;
            send(socket_scheduler, &rechazo, sizeof(int), 0);
            return;
        }

        pthread_mutex_lock(&mutex_procesos);
        t_proceso_memoria* p = buscar_proceso(pid);
        t_segmento* seg_real = buscar_segmento(p, seg->id_segmento);
        int base_fisica = seg_real->base;
        pthread_mutex_unlock(&mutex_procesos);

        escribir_en_stick(base_fisica, seg->contenido, seg->tamanio);
        free(seg->contenido);
    }

    list_destroy_and_destroy_elements(segmentos_recuperados, free);

    log_info(logger, "## PID: %d - Restaurado exitosamente. Segmentos re-creados.", pid);
    int aceptado = 1;
    send(socket_scheduler, &aceptado, sizeof(int), 0);
}
*/

void op_finalizar_proceso(int socket) {
    t_list* args = recibir_paquete(socket);
    int pid = *(int*) list_get(args, 0);
    list_destroy_and_destroy_elements(args, free);

    finalizar_proceso(pid);

    int ok = 1;
    send(socket, &ok, sizeof(int), 0);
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

    t_paquete* paquete = crear_paquete(GUARDAR_EN_SWAP); 
    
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
        for (int j = 0; j < list_size(p->tabla_segmentos); j++) {
            t_segmento* s = list_get(p->tabla_segmentos, j);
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

    pthread_mutex_unlock(&mutex_huecos);
    pthread_mutex_unlock(&mutex_procesos);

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

    int ok = 1;
    send(socket, &ok, sizeof(int), 0);
}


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

