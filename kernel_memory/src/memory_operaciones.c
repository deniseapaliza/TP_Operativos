#include "memory_operaciones.h"
 
/* ------------------------------------------------------------------ */
/* manejar_operacion                                                    */
/* ------------------------------------------------------------------ */
void manejar_operacion(int socket, op_code op) {
 
    log_info(logger, "Memoria recibió código de operación: %d", op);

    switch (op) {
        case INICIAR_ESTRUCTURAS_MEMORIA:
            op_init(socket);
            break;
        case PEDIR_CONTEXTO:
            op_pedir_contexto(socket);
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

/*
void op_init(int socket){
    int pid,len;
    recv(socket,&pid,sizeof(int),MSG_WAITALL);
    recv(socket,&len,sizeof(int),MSG_WAITALL);

    char* path = malloc(len);
    recv(socket,path,len,MSG_WAITALL);

    iniciar_proceso(pid,path);
    free(path);
}
*/

/*void op_fetch(int socket){
    // esta es la estructura donde vamos a recibir el pid y el pc
    t_fetch_req req;

    // recibimos los bytes del socket
    if (recv(socket, &req, sizeof(t_fetch_req), MSG_WAITALL) <= 0) {
        log_error(logger, "Error fetch");
        return; 
    }

    log_info(logger, "DEBUG: Recibí pedido de FETCH. PID: %d, PC: %d", req.pid, req.pc);

    // buscamos la instruccion de la lista de procesos
    char* instr = obtener_instruccion(req.pid,req.pc);

    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s",req.pid, req.pc, instr);

    // calculamos el tamaño. el +1 porque contamos el centinela
    int size = strlen(instr)+1;

    // mandamos el tamaño paa que cpu sepa cuantoreservar
    send(socket, &size, sizeof(int), 0);
    // le madnamos el string de la isntruccicon
    send(socket, instr, size, 0);

    free(instr);
}

void op_pedir_contexto(int socket) {
    int pid;
    recv(socket, &pid, sizeof(int), MSG_WAITALL);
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
    log_info(logger, "## PID: %d - Contexto enviado a CPU", pid);
}

void op_guardar_contexto(t_contexto* ctx){

    if (recv(socket, &ctx, sizeof(t_contexto), MSG_WAITALL) <= 0) {
        log_error(logger, "Error al recibir contexto para guardar");
        return;
    }
    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(ctx->pid);

    if (p != NULL) {
        p->contexto = ctx;
        pthread_mutex_unlock(&mutex_procesos);
        log_info(logger, "## PID: %d - Contexto guardado correctamente", ctx->pid);
    } else {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "Error: intentando guardar contexto de PID inexistente: %d", ctx->pid);
    }
}
*/
void op_fetch(int socket) {
    t_list* args = recibir_paquete(socket);

    int* pid_ptr = list_get(args, 0);
    int* pc_ptr  = list_get(args, 1);
    int pid = *pid_ptr;
    int pc  = *pc_ptr;

    list_destroy_and_destroy_elements(args, free);

    log_info(logger, "DEBUG: Recibí pedido de FETCH. PID: %d, PC: %d", pid, pc);

    char* instr = obtener_instruccion(pid, pc);
    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instr);

    int size = strlen(instr) + 1;
    send(socket, &size, sizeof(int), 0);
    send(socket, instr, size, 0);

    free(instr);
}



void op_pedir_contexto(int socket) {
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
    log_info(logger, "## PID: %d - Contexto enviado a CPU", pid);
}

void op_guardar_contexto(int socket) {
    t_list* args = recibir_paquete(socket);
    
    if (args == NULL || list_size(args) == 0) {
        log_error(logger, "Error al recibir contexto para guardar");
        return;
    }
        
    t_contexto* ctx_ptr = list_get(args, 0);
    t_contexto ctx = *ctx_ptr;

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
/* op_espacio  (mock check 2)                                           */
void op_espacio(int socket){
    int espacio = 1024;
    send(socket,&espacio,sizeof(int),0);
}
/* op_espacio  (mock check 2)                                           */
void op_leer_memoria(int socket){
    int ok = 1;
    send(socket,&ok,sizeof(int),0);
    log_info(logger, "## Lectura de memoria (mock)");
}

void op_escribir_memoria(int socket) {
    int ok = 1;
    send(socket, &ok, sizeof(int), 0);
    log_info(logger, "## Escritura de memoria (mock)");
}