#include "cpu_ciclo_de_instruccion.h"


void ejecutar_ciclo_instruccion(t_contexto* ctx) {
        bool proceso_terminado = false;

        while (!proceso_terminado) {
            //FETCH: pedimos la instrucción a memoria
            char* instruccion = pedir_instruccion_a_memoria(ctx->pid, ctx->PC);
            if (instruccion == NULL) {
                log_error(logger, "Error: No se pudo obtener la instrucción");
                return; 
            }

            log_info(logger, "## PID: %d - FETCH - PC: %d - %s", ctx->pid, ctx->PC, instruccion);

            
            //DECODE: dividimos en tokens la expresuin
            //ejemplo: SUM AX BX
            char** tokens = string_split(instruccion, " ");
            if (tokens == NULL || tokens[0] == NULL) {
                 free(instruccion);
                return;
            }
            
            //EXECUTE: se ejecuta la instruccion
            tipo_de_accion accion = ejecutar_instruccion(ctx, tokens);

            switch(accion) {
                case CONTINUAR_EJECUCION:
                    ctx->PC++;
                    break;
                case LLEGADA_DE_SYSCALL:
                    enviar_contexto_a_memoria(ctx);
                    solicitar_syscall_al_kernel(ctx->pid, tokens);
                    proceso_terminado = true; 
                    break;
                case LLEGADA_DE_IO:
                    enviar_contexto_a_memoria(ctx); // no estaria funcionando el llegada de syscall para el io asi que creo este case
                    proceso_terminado = true;       
                    break;

                case FINALIZAR_PROCESO:
                    log_info(logger, "## PID: %d - Finalizado por EXIT", ctx->pid);
                    enviar_contexto_a_memoria(ctx);
                    finalizar_ejecucion_en_cpu(ctx, MOTIVO_EXIT_SUCCESS);
                    proceso_terminado = true;
                    break;

                case ERROR_SEGMENTACION:
                    log_error(logger, "## PID: %d - Error de Segmentación", ctx->pid);
                    enviar_contexto_a_memoria(ctx);
                    finalizar_ejecucion_en_cpu(ctx, MOTIVO_SEGMENTATION_FAULT);
                    proceso_terminado = true;
                    break;

                }

        
        
            //liberamos todo para que no haya fugas de memoria
            string_array_destroy(tokens);
            free(instruccion);
        }
        
            // 4. CHECK INTERRUPT (Solo si la instrucción anterior fue común como SET o SUM)
        if (!proceso_terminado /*&& check_interrupt()*/) {
            log_info(logger, "## PID: %d - Desalojado por interrupción", ctx->pid);
            enviar_contexto_a_memoria(ctx);
            finalizar_ejecucion_en_cpu(ctx, MOTIVO_FIN_DE_QUANTUM); //se abisa qe fue por quantum
            proceso_terminado = true;
        }
    }

    

tipo_de_accion ejecutar_instruccion(t_contexto* ctx, char** tokens) {
    tipo_de_codigo_ins codigo = obtener_codigo(tokens[0]);
    
    switch (codigo) {
        case INS_NOOP:
            //TODO
            break;

        case INS_MOV_IN: //para check3
            //TODO
            break;

        case INS_MOV_OUT: //para check3
            //TODO
            break;

        case INS_COPY_MEM: //para check3
            //TODO
            break;

        case INS_SET:   
            ejecutar_set(ctx, tokens[1], tokens[2]); // VER PARAMETROS
            return CONTINUAR_EJECUCION;
            break;

        case INS_SUM:
            ejecutar_sum(ctx, tokens[1], tokens[2]); //VER PARAMETROS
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
            return LLEGADA_DE_SYSCALL;
            break;
        
        case INS_MUTEX_UNLOCK: 
            ejecutar_mutex_unlock(ctx, tokens[1]);
            return LLEGADA_DE_SYSCALL;
            break;
            
        case INS_MEM_ALLOC: //para check3
            //TODO
        case INS_STDOUT:
            //TODO
        case INS_STDIN:
            //TODO
        case INS_INIT_PROC:
            //TODO
        case INS_MEM_FREE: //para check3
            //TODO
        case INS_MUTEX_LOCK: 
            ejecutar_mutex_lock(ctx, tokens[1]);
            return LLEGADA_DE_SYSCALL;
            break;
        
        case INS_SLEEP:
            ejecutar_sleep(ctx, tokens[1]);
            return LLEGADA_DE_IO; // FIJARSE si hay que hacer llegada de syscall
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





