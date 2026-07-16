#include "memory_handlers.h"

int recibir_handshake(int socket){
    int modulo;
    if(recv(socket, &modulo, sizeof(int), MSG_WAITALL) <= 0)
        return -1;
    return modulo;
}

void manejar_handshake(int socket, int modulo) {
    switch (modulo) {
        case MOD_CPU_PROCESOS:
            manejar_cpu(socket);
            break;
        case MOD_KERNEL:
            manejar_kernel_scheduler(socket);
            break;
        case MOD_MEMORY_STICK:
            manejar_memory_stick(socket);
            break;
        case MOD_SWAP:
            manejar_swap(socket);
            break;
        case MOD_KERNEL_NOTIFICACIONES:
            manejar_kernel_notificaciones(socket);
            break;

        default:
            log_warning(logger, "Modulo desconocido: %d", modulo);
            break;
    }
}


void manejar_kernel_notificaciones(int socket) {
    fd_scheduler_notificaciones=socket;
    log_info(logger, "## Socket de notificaciones del Kernel conectado");
    return;
}

 void manejar_swap(int socket) {
    fd_swap = socket;

    int tamanio_bloque, tamanio_file;
    recv(fd_swap, &tamanio_bloque, sizeof(int), MSG_WAITALL);
    recv(fd_swap, &tamanio_file, sizeof(int), MSG_WAITALL);

    log_info(logger, "DEBUG SWAP: block_size=%d file_size=%d", tamanio_bloque, tamanio_file);

    int cant_bloques = tamanio_file / tamanio_bloque;
    int bytes_necesarios = (cant_bloques + 7) / 8;
    void* memoria_cruda = calloc(bytes_necesarios, 1);
    t_bitarray* nuevo_mapa = bitarray_create_with_mode(memoria_cruda, bytes_necesarios, LSB_FIRST);

    pthread_mutex_lock(&mutex_swap);
    tamanio_bloque_swap = tamanio_bloque;
    tamanio_swap_file = tamanio_file;
    cant_bloques_swap_file = cant_bloques;
    mapa_swap = nuevo_mapa;
    pthread_mutex_unlock(&mutex_swap);

    log_info(logger, "## SWAP Conectado - Block size: %d, Capacidad: %d bloques", tamanio_bloque_swap, cant_bloques_swap_file);
}

/*
void manejar_swap(int socket) {
    fd_swap = socket;

    recv(fd_swap, &tamanio_bloque_swap, sizeof(int), MSG_WAITALL);
    recv(fd_swap, &tamanio_swap_file, sizeof(int), MSG_WAITALL);

    log_info(logger, "DEBUG SWAP: block_size=%d file_size=%d", tamanio_bloque_swap, tamanio_swap_file);
            
    cant_bloques_swap_file = tamanio_swap_file / tamanio_bloque_swap;
            
    int bytes_necesarios = (cant_bloques_swap_file + 7) / 8; 

    void* memoria_cruda = calloc(bytes_necesarios, 1);

    mapa_swap = bitarray_create_with_mode(memoria_cruda, bytes_necesarios, LSB_FIRST);
            
    pthread_mutex_init(&mutex_swap, NULL);
            
    log_info(logger, "## SWAP Conectado - Block size: %d, Capacidad: %d bloques", tamanio_bloque_swap, cant_bloques_swap_file);
 
}*/
            
void manejar_cpu(int socket){

    int id_cpu;
    if (recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(logger, "Error al recibir ID CPU");
        return;
    }

    log_info(logger, "## CPU %d Conectada", id_cpu);
}
/* Guarda el fd del Kernel Scheduler en la variable global para poder
  notificarle la necesidad de compactación desde op_crear_segmento.*/
void manejar_kernel_scheduler(int socket) {
    pthread_mutex_lock(&mutex_fd_ks);
    fd_kernel_scheduler = socket;
    pthread_mutex_unlock(&mutex_fd_ks);
    
    log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", socket);
}

void manejar_memory_stick(int socket){

    int tamanio;
    if (recv(socket, &tamanio, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(logger, "Error recibiendo tamaño de memory stick");
        return;
    }

    //recibe el ip memory stuck, que tiene que guardarla para poder pasarsela a cpu
    int len_ip;
    recv(socket,&len_ip,sizeof(int),MSG_WAITALL);
    char* ip = malloc(len_ip);
    recv(socket,ip,len_ip,MSG_WAITALL);

    //recibe el puerto dond esta escuchando el memory stick
    int len_puerto;
    recv(socket,&len_puerto,sizeof(int),MSG_WAITALL);
    char* puerto = malloc(len_puerto);
    recv(socket,puerto,len_puerto,MSG_WAITALL);

    //gyarda toda la info del stick en un struct
    t_info_stick* info = malloc(sizeof(t_info_stick));
    info->ip = ip;
    info->puerto = puerto;
    info->tamanio = tamanio;
    info->socket  = socket; 
    info->fd_conexion = -1;  // lazy connection
    pthread_mutex_init(&info->mutex_fd, NULL);


    pthread_mutex_lock(&mutex_sticks); //para que no se concect otro stick alm ismo tiempo
    int base_nueva = 0;
    for (int i = 0; i < list_size(lista_sticks_disponibles); i++) {
        t_info_stick* s = list_get(lista_sticks_disponibles, i);
        base_nueva += s->tamanio;
    }


    list_add(lista_sticks_disponibles, info); 
    pthread_mutex_unlock(&mutex_sticks);
    log_info(logger, "## Memory Stick de %d bytes Conectada (%s:%s)", tamanio, ip, puerto);

    agregar_hueco(base_nueva, tamanio);

    pthread_mutex_lock(&mutex_fd_ks);
    if (fd_kernel_scheduler != -1) {
        op_code codigo = NOTIF_MAS_MEMORIA;
        send(fd_scheduler_notificaciones, &codigo, sizeof(op_code), 0);
    }
    pthread_mutex_unlock(&mutex_fd_ks);
    
}

/*void manejar_desconexion_stick(int socket) {
    pthread_mutex_lock(&mutex_sticks);

    for (int i = 0; i < list_size(lista_sticks_disponibles); i++) {
        t_info_stick* s = list_get(lista_sticks_disponibles, i);
        if (s->socket == socket) {
            log_error(logger, "Memory Stick desconectado (%s:%s) - Memoria corrupta", s->ip, s->puerto);
            list_remove(lista_sticks_disponibles, i);
            free(s->ip);
            free(s->puerto);
            free(s);
            break;
        }
    }

    pthread_mutex_unlock(&mutex_sticks);

    if (fd_kernel_scheduler != -1) {
        pthread_mutex_lock(&mutex_fd_ks);  //proteger send concurrente
        op_code bsod = NOTIF_CORRUPCION_MEMORIA;
        send(fd_kernel_scheduler, &bsod, sizeof(op_code), 0);
        pthread_mutex_unlock(&mutex_fd_ks);
        log_error(logger, "## BSOD notificado al Kernel Scheduler");
    }
}*/
void manejar_desconexion_stick(int socket) {
    pthread_mutex_lock(&mutex_sticks);

    for (int i = 0; i < list_size(lista_sticks_disponibles); i++) {
        t_info_stick* s = list_get(lista_sticks_disponibles, i);
        if (s->socket == socket) {
            log_error(logger, "Memory Stick desconectado (%s:%s) - Memoria corrupta", s->ip, s->puerto);
            list_remove(lista_sticks_disponibles, i);
            free(s->ip);
            free(s->puerto);
            free(s);
            break;
        }
    }

    pthread_mutex_unlock(&mutex_sticks);

    // Se cambió fd_kernel_scheduler por fd_scheduler_notificaciones
    if (fd_scheduler_notificaciones != -1) {
        pthread_mutex_lock(&mutex_fd_ks);  // Proteger send concurrente
        op_code bsod = NOTIF_CORRUPCION_MEMORIA;
        send(fd_scheduler_notificaciones, &bsod, sizeof(op_code), 0);
        pthread_mutex_unlock(&mutex_fd_ks);
        log_error(logger, "## BSOD notificado al Kernel Scheduler");
    }

    // Esperamos un instante para asegurar la transmisión y cerramos el módulo por corrupción (BSOD)
    usleep(100000); // 100ms
    log_error(logger, "## Finalizando Kernel Memory por desconexión de Memory Stick (BSOD)");
    terminar_memory();
    exit(EXIT_FAILURE);
}


void loop_peticiones(int socket, int modulo) {
    while (1) {
        op_code op = recibir_operacion(socket);
 
        if (op == -1) {
            log_warning(logger, "Cliente desconectado (socket=%d modulo=%d)", socket, modulo);
            // ← Si era un stick, notificar BSOD al scheduler
            if (modulo == MOD_MEMORY_STICK)
                manejar_desconexion_stick(socket);
            break;
        }
 
        manejar_operacion(socket, op);
    }
}

// atender_cliente                                          
void* atender_cliente(void* arg) {
    int socket = *(int*)arg;
    free(arg);
 
    int modulo = recibir_handshake(socket);
    if (modulo == -1) {
        log_error(logger, "Error al recibir handshake. Cortando conexión.");
        close(socket);
        return NULL;
    }
 
    manejar_handshake(socket, modulo);

    if (modulo == MOD_SWAP || modulo == MOD_KERNEL_NOTIFICACIONES)
        return NULL;

    /* si el módulo es desconocido, manejar_handshake ya logueó el warning;
       cerramos igualmente para no dejar el socket colgado */
    if (modulo != MOD_CPU_PROCESOS    &&
        modulo != MOD_KERNEL &&
        modulo != MOD_MEMORY_STICK) {
        close(socket);
        return NULL;
    }
 
    
    loop_peticiones(socket, modulo);
    if(modulo != MOD_KERNEL)
        close(socket);
    
    return NULL;
}




