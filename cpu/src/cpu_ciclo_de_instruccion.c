#include "cpu_ciclo_de_instruccion.h"


void ejecutar_ciclo_instruccion(t_contexto* ctx) {
        bool proceso_terminado = false;

        while (!proceso_terminado) {
            // pedimos la instruccoin a la memoria
            //FETCH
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
    // El log específico de qué syscall fue debería estar dentro de ejecutar_instruccion
                    enviar_contexto_a_memoria(ctx);
                    // Acá podrías avisar al Kernel: "Che, se bloqueó por tal cosa"
                    enviar_accion_a_scheduler(ctx, tokens); //le mandamos el motivo especifco al kernel
                    proceso_terminado = true; 
                    break;


                case FINALIZAR_PROCESO:
                    log_info(logger, "## PID: %d - Finalizado por EXIT", ctx->pid);
                    enviar_contexto_a_memoria(ctx);
                    enviar_motivo_finalizacion_a_kernel(ctx->pid, EXIT_SUCCESS);
                    proceso_terminado = true;
                    break;
                        
                case ERROR_SEGMENTACION:
                    log_error(logger, "Instrucción no implementada: %s", tokens[0]);
                    proceso_terminado = true;
                    break;
                }

                case PAUSAR_POR_SYSCALL:
        enviar_contexto_a_memoria(ctx);
        avisar_desalojo_al_kernel(ctx->pid, PROXIMA_SYSCALL, tokens);
        proceso_terminado = true; 
        break;

    case FINALIZAR_PROCESO:
        enviar_contexto_a_memoria(ctx);
        avisar_desalojo_al_kernel(ctx->pid, EXIT_SUCCESS, NULL);
        proceso_terminado = true;
        break;

                case ERROR_SEGMENTACION:
                    log_error(logger, "## PID: %d - Error de Segmentación", ctx->pid);
                    enviar_contexto_a_memoria(ctx);
                    enviar_motivo_finalizacion_a_kernel(ctx->pid, SEGV_FAULT);
                    proceso_terminado = true;
                    break;
        }
        

            //liberamos todo para que no haya fugas de memoria
            string_array_destroy(tokens);
            free(instruccion);

            // 4. CHECK INTERRUPT (Solo si la instrucción anterior fue común como SET o SUM)
        if (!proceso_terminado && check_interrupt()) {
            log_info(logger, "## PID: %d - Desalojado por interrupción", ctx->pid);
            enviar_contexto_a_memoria(ctx);
            enviar_accion_a_kernel_desalojo(ctx->pid); // Avisamos que fue por Quantum
            proceso_terminado = true;
        }

            if(!proceso_terminado && check_interrupt()) {
                log_info(logger, "## PID: %d - Desalojado por interrupción", ctx->pid);
                enviar_contexto_a_memoria(ctx);
            }

            if (check_interrupt()) {
                enviar_contexto_a_memoria(ctx);
                proceso_terminado = true;
            }

    }
void finalizar_ejecucion_en_cpu(int pid, t_motivo_desalojo motivo) {
    

    t_paquete* paquete = crear_paquete(DESALOJO_PROCESO);


    // Mandamos el PID primeroj
    agregar_a_paquete(paquete, &pid, sizeof(int));
    // Mandamos el motivo después
    agregar_a_paquete(paquete, &motivo, sizeof(t_motivo_desalojo));

    enviar_paquete(paquete, fd_kernel_dispatch);
    eliminar_paquete(paquete);
}

void solicitar_syscall_al_kernel(int pid, char** tokens) {
    t_paquete* paquete = crear_paquete(PAUSAR_POR_SYSCALL);

    // 1. Identificamos el proceso
    agregar_a_paquete(paquete, &pid, sizeof(int));

    // 2. Mandamos la instrucción (ej: "SLEEP")
    agregar_a_paquete(paquete, tokens[0], strlen(tokens[0]) + 1);

    // 3. Mandamos el parámetro (ej: "1000") si existe
    if (tokens[1] != NULL) {
        agregar_a_paquete(paquete, tokens[1], strlen(tokens[1]) + 1);
    }

    enviar_paquete(paquete, fd_kernel_dispatch);
    eliminar_paquete(paquete);
}



void avisar_desalojo_al_kernel(int pid, t_motivo_desalojo motivo, char** tokens) {
    t_paquete* paquete = crear_paquete(DESALOJO_PROCESO);
    
    // 1. Siempre mandamos el PID y el motivo
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &motivo, sizeof(t_motivo_desalojo));

    // 2. Si es una Syscall (como SLEEP), mandamos los parámetros extras
    if(motivo == PROXIMA_SYSCALL) {
        // Mandamos el nombre de la instrucción (ej: SLEEP)
        agregar_a_paquete(paquete, tokens[0], strlen(tokens[0]) + 1);
        // Mandamos el parámetro (ej: 1000) si existe
        if (tokens[1] != NULL) {
            agregar_a_paquete(paquete, tokens[1], strlen(tokens[1]) + 1);
        }
    }

    enviar_paquete(paquete, fd_kernel_dispatch);
    eliminar_paquete(paquete);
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





