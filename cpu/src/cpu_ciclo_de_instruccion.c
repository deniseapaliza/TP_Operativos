#include "cpu_ciclo_de_instruccion.h"


void ejecutar_ciclo_instruccion(t_contexto* ctx) {
        bool proceso_terminado = false;

        while (!proceso_terminado) {
            // pedimos la instruccoin a la memoria
            char* instruccion = pedir_instruccion_a_memoria(ctx->pid, ctx->PC);
            log_info(logger, "## PID: %d - FETCH - PC: %d - %s", ctx->pid, ctx->PC, instruccion);

            
            //divido la instruccion en tokens
            //ejemplo: SUM AX BX
            char** tokens = string_split(instruccion, " ");
        
            tipo_de_accion accion = ejecutar_instruccion(ctx, tokens);

            switch(accion) {
                case CONTINUAR_EJECUCION:
                    ctx->PC++;
                    break;
                    
                case PAUSAR_POR_SYSCALL:
                    proceso_terminado = true;
                case FINALIZAR_PROCESO:
                    enviar_contexto_a_memoria(ctx);
                    // hay que avisar al scheduler que paramos
                    proceso_terminado = true;
                    break;
                        
                case ERROR_SEGMENTACION:
                    log_error(logger, "Instrucción no implementada: %s", tokens[0]);
                    proceso_terminado = true;
                    break;
                }
        }

            //liberamos todo para que no haya fugas de memoria
            string_array_destroy(tokens);
            free(instruccion);

            if (check_interrupt()) {
                enviar_contexto_a_memoria(ctx);
                proceso_terminado = true;
            }
        
}



char* pedir_instruccion_a_memoria(int pid, int pc) {
    // la operacio que se va a hacer
    op_code operacion = FETCH_INSTRUCCION;
    send(fd_kernel_memory, &operacion, sizeof(op_code), 0);

    // enviamos los datos como los espera el kernel memory
    t_fetch_req req;
    req.pid = pid;
    req.pc = pc;
    send(fd_kernel_memory, &req, sizeof(t_fetch_req), 0);

    // se recibe el tamaño de la cadena que devuelve el kernel memory
    int size_instruccion;
    recv(fd_kernel_memory, &size_instruccion, sizeof(int), MSG_WAITALL);

    // ahora si recibimos el texto de la instruccion
    char* instruccion = malloc(size_instruccion);
    recv(fd_kernel_memory, instruccion, size_instruccion, MSG_WAITALL);

    return instruccion;
}



tipo_de_accion ejecutar_instruccion(t_contexto* ctx, char** tokens) {
    tipo_de_codigo_ins codigo = obtener_codigo(tokens[0]);
    
    switch (codigo) {
        case INS_NOOP:
            //TODO
            break;

        case INS_MOV_IN:
            //TODO
            break;

        case INS_MOV_OUT:
            //TODO
            break;

        case INS_COPY_MEM:
            //TODO
            break;

        case INS_SET:   
            ejecutar_set(ctx, tokens[1], tokens[2]); // VER PARAMETROS
            return CONTINUAR_EJECUCION;
            break;

        case INS_SUM:
            ejecutar_sum(ctx, tokens[2], tokens[1]); //VER PARAMETROS
            return CONTINUAR_EJECUCION;
            break;

        case INS_SUB: 
            ejecutar_sub(ctx, tokens[1], tokens[2]); 
            return CONTINUAR_EJECUCION;
            break;

        case INS_JNZ: 
            ejecutar_jnz(ctx, tokens[1], tokens[2]); 
            return CONTINUAR_EJECUCION;
            break;

        case INS_MUTEX_CREATE: 
            ejecutar_mutex_create(ctx, tokens[1]);
            return PAUSAR_POR_SYSCALL;
            break;
        
        case INS_MUTEX_UNLOCK: 
            ejecutar_mutex_unlock(ctx, tokens[1]);
            return PAUSAR_POR_SYSCALL;
            break;
            
        case INS_MEM_ALLOC:
            //TODO
        case INS_STDOUT:
            //TODO
        case INS_STDIN:
            //TODO
        case INS_INIT_PROC:
            //TODO
        case INS_MEM_FREE:
            //TODO
        case INS_MUTEX_LOCK: 
            ejecutar_mutex_lock(ctx, tokens[1])
            return PAUSAR_POR_SYSCALL;
            break;
        
        case INS_SLEEP:
            ejecutar_sleep(tokens[1])
            return PAUSAR_POR_SYSCALL; // en las de este tipo el kernel nos debe bloquear
            break;

        case INS_EXIT:
            return FINALIZAR_PROCESO;

        default:
            return ERROR_SEGMENTACION;
    }
}


bool check_interrupt() {
    /*
    Vos la implementás. Normalmente, en el TP, la CPU tiene una conexión abierta con el Scheduler.
    Cuando el Scheduler decide que tu proceso ya usó su tiempo (quantum) o que tiene que cambiar
    de proceso, te manda un mensaje por un socket.


    El truco: Esta función NO puede bloquearse. Si hacés un recv() adentro que se queda esperando,
    la CPU se clava y no ejecuta más instrucciones. Tenés que usar select o poll
    (o recv con MSG_DONTWAIT) para ver si hay algo en el socket. Si hay mensaje, devolvés true.
    Si no, false.
    */
   return false;
}





