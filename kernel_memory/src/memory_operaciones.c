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



void op_suspender_proceso(int socket) {
    int pid = recibir_pid(socket);
    log_info(logger, "## Memoria: Solicitud de suspensión recibida para PID %d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);

    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "No se encontró el PID %d para suspender", pid);
        int rechazo = 0;
        send(socket, &rechazo, sizeof(int), 0);
        return;
    }

    t_list* segmentos_a_migrar = list_create();
    for (int i = 0; i < list_size(p->contexto.tabla_de_segmentos); i++) {
        t_segmento* orig = list_get(p->contexto.tabla_de_segmentos, i);
        t_segmento* clon = malloc(sizeof(t_segmento));
        clon->id_segmento = orig->id_segmento;
        clon->base        = orig->base;
        clon->limite      = orig->limite;
        list_add(segmentos_a_migrar, clon);
    }
    pthread_mutex_unlock(&mutex_procesos);

    int bloques_necesarios_total = 0;
    for (int i = 0; i < list_size(segmentos_a_migrar); i++) {
        t_segmento* seg = list_get(segmentos_a_migrar, i);
        bloques_necesarios_total += calcular_bloques_necesarios(seg->limite);
    }

    pthread_mutex_lock(&mutex_swap);
    int libres = contar_bloques_libres();
    pthread_mutex_unlock(&mutex_swap);

    if (libres < bloques_necesarios_total) {
        log_error(logger, "No hay bloques suficientes en SWAP para PID %d", pid);
        list_destroy_and_destroy_elements(segmentos_a_migrar, free);
        int rechazo = 0;
        send(socket, &rechazo, sizeof(int), 0);
        return;
    }

    for (int i = 0; i < list_size(segmentos_a_migrar); i++) {
        t_segmento* seg = list_get(segmentos_a_migrar, i);

        void* contenido = leer_fisico((uint32_t)seg->base, seg->limite);

        t_segmento_suspendido* info = malloc(sizeof(t_segmento_suspendido));
        info->pid               = pid;  // ← FALTABA ESTO
        info->id_segmento       = seg->id_segmento;
        info->limite            = seg->limite;
        info->bloques_asignados = list_create();

        int offset = 0;
        while (offset < seg->limite) {

            pthread_mutex_lock(&mutex_swap);
            int num_bloque = buscar_bloque_libre();
            bitarray_set_bit(mapa_swap, num_bloque);
            pthread_mutex_unlock(&mutex_swap);

            int* ptr_bloque = malloc(sizeof(int));
            *ptr_bloque = num_bloque;
            list_add(info->bloques_asignados, ptr_bloque);

            int bytes_restantes = seg->limite - offset;
            int bytes_a_copiar;
            if (bytes_restantes < tamanio_bloque_swap) {
                bytes_a_copiar = bytes_restantes;
            } else {
                bytes_a_copiar = tamanio_bloque_swap;
            }

            void* buffer_bloque = calloc(1, tamanio_bloque_swap);
            memcpy(buffer_bloque, contenido + offset, bytes_a_copiar);

            op_code op = ESCRITURA_SWAP;
            send(fd_swap, &op, sizeof(op_code), 0);
            send(fd_swap, &num_bloque, sizeof(int), 0);
            send(fd_swap, buffer_bloque, tamanio_bloque_swap, 0);
            free(buffer_bloque);

            op_code rta;
            recv(fd_swap, &rta, sizeof(op_code), MSG_WAITALL);
            if (rta != ESCRITURA_EXITOSA) {
                log_error(logger, "SWAP falló al escribir bloque %d del PID %d", num_bloque, pid);
            }

            offset += bytes_a_copiar;
        }

        free(contenido);

        list_add(procesos_swapeados, info);

        eliminar_segmento(pid, seg->id_segmento);
    }

    list_destroy_and_destroy_elements(segmentos_a_migrar, free);
    log_info(logger, "## PID: %d - Suspendido y Memoria Principal Liberada", pid);

    int ok = 1;
    send(socket, &ok, sizeof(int), 0);
}


int contar_bloques_libres() {
    int bloques_libres = 0;
    for (int i = 0; i < cant_bloques_swap_file; i++) {
        if (!bitarray_test_bit(mapa_swap, i)) {
            bloques_libres++;
        }
    }
    return bloques_libres;
}


int buscar_bloque_libre() {
    for (int i = 0; i < cant_bloques_swap_file; i++) {
        if (!bitarray_test_bit(mapa_swap, i)) {
            return i;
        }
    }
    return -1;
}

int calcular_bloques_necesarios(int tamanio_segmento) {
    return (tamanio_segmento + tamanio_bloque_swap - 1) / tamanio_bloque_swap;
}


/*
void enviar_bloque_a_swap(int pid, int num_bloque, void* contenido, int bytes_a_escribir) {
    t_paquete* paquete = crear_paquete(ESCRITURA_SWAP); 
    
    // Le mandamos el PID (opcional pero bueno para logs de SWAP), nro de bloque, el tamaño y los datos
    agregar_a_paquete(paquete, &pid, sizeof(int)); 
    agregar_a_paquete(paquete, &num_bloque, sizeof(int));
    agregar_a_paquete(paquete, &bytes_a_escribir, sizeof(int));
    agregar_a_paquete(paquete, contenido, bytes_a_escribir);
    
    enviar_paquete(paquete, fd_swap);
    eliminar_paquete(paquete);
    
    // Esperamos la confirmación del SWAP ("OK" = 1) para sincronizar
    recv(fd_swap, &rta, sizeof(int), MSG_WAITALL);
}
*/

void op_des_suspender_proceso(int socket_scheduler) {
    int pid = recibir_pid(socket_scheduler);
    log_info(logger, "## Evaluando des-suspensión para PID %d", pid);

    // ---- 1. Buscamos todos los segmentos suspendidos de este PID ----
    // Juntamos primero cuánto necesitamos en total para ver si hay espacio en RAM
    int tamanio_total_necesitado = 0;
    t_list* infos_del_pid = list_create(); // lista de t_segmento_suspendido* de este PID
    
    pthread_mutex_lock(&mutex_swap);
    for (int i = 0; i < list_size(procesos_swapeados); i++) {
        t_segmento_suspendido* info = list_get(procesos_swapeados, i);
        if (info->pid == pid) {
            tamanio_total_necesitado += info->limite;
            list_add(infos_del_pid, info); // Solo agregamos el puntero, no clonamos
        }
    }
    pthread_mutex_unlock(&mutex_swap);

    if (list_is_empty(infos_del_pid)) {
        log_error(logger, " No tiene segmentos en SWAP, des-suspensión directa para PID %d", pid);
        list_destroy(infos_del_pid);
        int rechazo = 1;
        send(socket_scheduler, &rechazo, sizeof(int), 0);
        return;
    }

    // ---- 2. Verificamos si hay espacio en RAM sin necesidad de compactar ----
    // La consigna dice: si no hay hueco contiguo suficiente, NO se puede des-suspender
    int total_libre = obtener_memoria_libre();
    if (total_libre < tamanio_total_necesitado) {
        log_info(logger, "No hay espacio suficiente en RAM para des-suspender PID %d", pid);
        list_destroy(infos_del_pid);
        int rechazo = 0;
        send(socket_scheduler, &rechazo, sizeof(int), 0);
        return;
    }

    // ---- 3. Intentamos alocar TODOS los segmentos en la RAM ----
    // Si alguno no entra sin compactar, hacemos rollback de todos
    t_list* ids_creados = list_create(); // Para poder hacer rollback si algo falla

    for (int i = 0; i < list_size(infos_del_pid); i++) {
        t_segmento_suspendido* info = list_get(infos_del_pid, i);

        int resultado = crear_segmento(pid, info->id_segmento, info->limite);

        if (resultado < 0) {
            // No entró sin compactar → rollback de lo que creamos hasta ahora
            log_warning(logger, "No se pudo crear segmento sin compactar para PID %d. Rollback.", pid);

            for (int k = 0; k < list_size(ids_creados); k++) {
                int id_a_borrar = *(int*)list_get(ids_creados, k);
                eliminar_segmento(pid, id_a_borrar);
            }

            list_destroy_and_destroy_elements(ids_creados, free);
            list_destroy(infos_del_pid);
            int rechazo = 0;
            send(socket_scheduler, &rechazo, sizeof(int), 0);
            return;
        }

        // Guardamos el id creado por si hay que hacer rollback más adelante
        int* id_guardado = malloc(sizeof(int));
        *id_guardado = info->id_segmento;
        list_add(ids_creados, id_guardado);
    }

    list_destroy_and_destroy_elements(ids_creados, free);

    // ---- 4. Ya tenemos lugar en la RAM. Ahora traemos los datos del SWAP ----
    for (int i = 0; i < list_size(infos_del_pid); i++) {
        t_segmento_suspendido* info = list_get(infos_del_pid, i);

        // Reconstruimos el contenido del segmento pegando bloque por bloque
        void* contenido_total = malloc(info->limite);
        int offset = 0;

        for (int j = 0; j < list_size(info->bloques_asignados); j++) {
            int num_bloque = *(int*)list_get(info->bloques_asignados, j);

            // Pedimos el bloque al SWAP
            void* chunk = leer_bloque_de_swap(num_bloque);

            // Liberamos ese bloque en el Bitmap (ya no está ocupado)
            pthread_mutex_lock(&mutex_swap);
            bitarray_clean_bit(mapa_swap, num_bloque);
            pthread_mutex_unlock(&mutex_swap);

            // Calculamos cuántos bytes útiles tiene este bloque
            int bytes_restantes = info->limite - offset;
            int bytes_a_copiar;
            if (bytes_restantes < tamanio_bloque_swap) {
                bytes_a_copiar = bytes_restantes; // Último bloque, puede ser más chico
            } else {
                bytes_a_copiar = tamanio_bloque_swap; // Bloque lleno
            }

            memcpy(contenido_total + offset, chunk, bytes_a_copiar);
            free(chunk);
            offset += bytes_a_copiar;
        }

        // Buscamos en la tabla de segmentos del proceso dónde quedó alojado en RAM
        pthread_mutex_lock(&mutex_procesos);
        t_proceso_memoria* proc  = buscar_proceso(pid);
        t_segmento* seg_en_ram   = buscar_segmento(proc, info->id_segmento);
        int base_fisica          = seg_en_ram->base;
        pthread_mutex_unlock(&mutex_procesos);

        // Escribimos el contenido reconstruido en la RAM
        escribir_fisico((uint32_t)base_fisica, contenido_total, info->limite);
        free(contenido_total);
    }

    // ---- 5. Limpiamos la info de SWAP de este PID de la lista global ----
    limpiar_info_swap_del_pid(pid);
    list_destroy(infos_del_pid);

    log_info(logger, "## PID: %d - Restaurado exitosamente desde SWAP.", pid);

    // Le avisamos al Scheduler que puede pasar el proceso a SUSP. READY
    int aceptado = 1;
    send(socket_scheduler, &aceptado, sizeof(int), 0);
}

// Busca en la lista global 'procesos_swapeados' la info de un segmento específico de un PID
// Devuelve NULL si no lo encuentra
t_segmento_suspendido* buscar_segmento_suspendido(int pid, int id_segmento) {
    for (int i = 0; i < list_size(procesos_swapeados); i++) {
        t_segmento_suspendido* info = list_get(procesos_swapeados, i);
        if (info->pid == pid && info->id_segmento == id_segmento) {
            return info;
        }
    }
    return NULL;
}

// Elimina y libera TODA la info de swap de un PID de la lista global
void limpiar_info_swap_del_pid(int pid) {
    for (int i = list_size(procesos_swapeados) - 1; i >= 0; i--) {
        t_segmento_suspendido* info = list_get(procesos_swapeados, i);
        if (info->pid == pid) {
            list_remove(procesos_swapeados, i);
            list_destroy_and_destroy_elements(info->bloques_asignados, free);
            free(info);
        }
    }
}

// Le pide a SWAP el contenido de un bloque y lo devuelve como void*
// El que llame es responsable de hacer free() de lo que devuelve
void* leer_bloque_de_swap(int num_bloque) {
    op_code op = LECTURA_SWAP;
    send(fd_swap, &op, sizeof(op_code), 0);
    send(fd_swap, &num_bloque, sizeof(int), 0);

    // Esperamos la confirmación (LECTURA_EXITOSA)
    op_code rta;
    recv(fd_swap, &rta, sizeof(op_code), MSG_WAITALL);
    if (rta != LECTURA_EXITOSA) {
    log_error(logger, "SWAP falló al leer bloque %d", num_bloque);
}

    // Recibimos el bloque crudo del tamaño de un bloque
    void* buffer = malloc(tamanio_bloque_swap);
    recv(fd_swap, buffer, tamanio_bloque_swap, MSG_WAITALL);

    return buffer;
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
/*void enviar_segmento_a_swap(int pid, int id_segmento, void* contenido, int limite) {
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
}*/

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
