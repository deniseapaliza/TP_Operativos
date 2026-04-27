/*#include "memory_operaciones.h"

void manejar_operacion(int socket, op_code op){

    switch(op){

        case INIT_PROC:
            op_init(socket);
            break;

        case FETCH_INSTRUCCION:
            op_fetch(socket);
            break;

        case PEDIR_CONTEXTO:
            op_pedir_contexto(socket);
            break;

        case GUARDAR_CONTEXTO:
            op_guardar_contexto(socket);
            break;

        case PEDIR_ESPACIO_LIBRE:
            op_espacio(socket);
            break;

        case LEER_MEMORIA:
        case ESCRIBIR_MEMORIA:
            op_memoria(socket);
            break;

        default:
            log_warning(logger, "Operacion desconocida");
            break;
    }
}

void op_init(int socket){
    int pid,len;
    recv(socket,&pid,sizeof(int),MSG_WAITALL);
    recv(socket,&len,sizeof(int),MSG_WAITALL);

    char* path = malloc(len);
    recv(socket,path,len,MSG_WAITALL);

    iniciar_proceso(pid,path);
    free(path);
}

void op_fetch(int socket){
    // esta es la estructura donde vamos a recibir el pid y el pc
    t_fetch_req req;

    // recibimos los bytes del socket
    if (recv(socket, &req, sizeof(t_fetch_req), MSG_WAITALL) <= 0) {
        log_error(logger, "Error fetch");
        break; // Si falla la recepción, salimos de este case
    }

    // buscamos la instruccion de la lista de procesos
    char* instr = obtener_instruccion(req.pid,req.pc);

    // (si devuelve null enviamos exit)
    if (instr == NULL) instr = "EXIT";

    // calculamos el tamaño. el +1 porque contamos el centinela
    int size = strlen(instr)+1;

    // mandamos el tamaño paa que cpu sepa cuantoreservar
    send(socket, &size, sizeof(int), 0);
    // le madnamos el string de la isntruccicon
    send(socket, instr, size, 0);

    log_info(logger,"## PID: %d - Obtener instrucción: %d - Instrucción: %s", req.pid,req.pc,instr);

    free(instr);
}

void op_pedir_contexto(int socket){
    int pid;
    recv(socket,&pid,sizeof(int),MSG_WAITALL);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);
    pthread_mutex_unlock(&mutex_procesos);

    if(p)
        send(socket,&(p->contexto),sizeof(t_contexto),0);
}

void op_guardar_contexto(int socket){

    t_contexto ctx;
    if (recv(socket, &ctx, sizeof(t_contexto), MSG_WAITALL) <= 0) {
        log_error(logger, "Error al recibir contexto para guardar");
        break;
    }
    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(ctx.pid);

    if(p) {
        p->contexto = ctx;
        log_info(logger, "## PID: %d - Contexto guardado correctamente", ctx_nuevo.pid);
    }
    else{
        log_error(logger, "Error: Intentando guardar contexto de PID inexistente: %d", ctx_nuevo.pid);
    }

    pthread_mutex_unlock(&mutex_procesos);
}

void op_espacio(int socket){
    int espacio = 1024;
    send(socket,&espacio,sizeof(int),0);
}

void op_memoria(int socket){
    int ok = 1;
    send(socket,&ok,sizeof(int),0);
}*/