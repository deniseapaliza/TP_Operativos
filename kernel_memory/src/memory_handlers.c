#include "memory_handlers.h"

int recibir_handshake(int socket){
    int modulo;
    if(recv(socket, &modulo, sizeof(int), MSG_WAITALL) <= 0)
        return -1;
    return modulo;
}

void manejar_handshake(int socket, int modulo) {
    switch (modulo) {
        case MOD_CPU:
            manejar_cpu(socket);
            break;
        case MOD_KERNEL:
            manejar_kernel_scheduler(socket);
            break;
        case MOD_MEMORY_STICK:
            manejar_memory_stick(socket);
            break;
        case MOD_SWAP:
            log_info(logger, "## SWAP Conectado");
            break;
        default:
            log_warning(logger, "Modulo desconocido: %d", modulo);
            break;
    }
}

void manejar_cpu(int socket){

    int id_cpu;
    if (recv(socket, &id_cpu, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(logger, "Error al recibir ID CPU");
        return;
    }

    log_info(logger, "## CPU %d Conectada", id_cpu);
}
/*
 * Guarda el fd del Kernel Scheduler en la variable global para poder
 * notificarle la necesidad de compactación desde op_crear_segmento.
*/
void manejar_kernel_scheduler(int socket) {
    fd_kernel_scheduler = socket;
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

    /* NUEVO (check 3): calcular la base física global de este stick.
     * Es la suma de los tamaños de todos los sticks ya conectados.
     * Así la memoria se ve como un espacio contiguo:
     *   stick 0: [0,        tam0)
     *   stick 1: [tam0,     tam0+tam1)
     *   stick 2: [tam0+tam1, tam0+tam1+tam2)   etc. */
    
    pthread_mutex_lock(&mutex_sticks); //para que no se concect otro stick alm ismo tiempo
    int base_nueva = 0;
    for (int i = 0; i < list_size(lista_sticks_disponibles); i++) {
        t_info_stick* s = list_get(lista_sticks_disponibles, i);
        base_nueva += s->tamanio;
    }


    list_add(lista_sticks_disponibles, info); 
    pthread_mutex_unlock(&mutex_sticks);
    log_info(logger, "## Memory Stick de %d bytes Conectada (%s:%s)", tamanio, ip, puerto);

    /* NUEVO (check 3): registrar el espacio nuevo como hueco libre */
    agregar_hueco(base_nueva, tamanio);


    /* NUEVO (check 3): notificar al Kernel Scheduler que hay más memoria disponible */
    if (fd_kernel_scheduler != -1) {
        op_code codigo = NOTIF_MAS_MEMORIA;
        send(fd_kernel_scheduler, &codigo, sizeof(op_code), 0); 
    }
}


void mandar_sticks_a_cpu() {

    t_paquete* paquete = crear_paquete(RESPUESTA_STICKS);

    int cantidad = list_size(lista_sticks_disponibles);
    agregar_a_paquete(paquete, &cantidad, sizeof(int));

    for (int i = 0; i < cantidad; i++) {
        t_info_stick* stick = list_get(lista_sticks_disponibles, i);
        
        agregar_a_paquete(paquete, stick->ip, strlen(stick->ip) + 1);
        agregar_a_paquete(paquete, stick->puerto, strlen(stick->puerto) + 1);
        agregar_a_paquete(paquete, &(stick->tamanio), sizeof(int));
    }
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);
}







void loop_peticiones(int socket) {
    while (1) {
        op_code op = recibir_operacion(socket);
 
        if (op == -1) {
            log_warning(logger, "Cliente desconectado (socket %d)", socket);
            break;
        }
 
        manejar_operacion(socket, op);
    }
}

/* ------------------------------------------------------------------ */
/* atender_cliente                                                    */
/* ------------------------------------------------------------------ */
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
 
    /* si el módulo es desconocido, manejar_handshake ya logueó el warning;
       cerramos igualmente para no dejar el socket colgado */
    if (modulo != MOD_CPU    &&
        modulo != MOD_KERNEL &&
        modulo != MOD_MEMORY_STICK &&
        modulo != MOD_SWAP) {
        close(socket);
        return NULL;
    }
 
    
    loop_peticiones(socket);
    if(modulo != MOD_KERNEL)
        close(socket);
    
    return NULL;
}