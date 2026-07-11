#include "cpu_ciclo_de_instruccion.h"



void ejecutar_ciclo_instruccion(t_contexto* ctx) {
        bool proceso_terminado = false;

        while (!proceso_terminado) {
            //FETCH: pedimos la instrucción a memoria
            char* instruccion = pedir_instruccion_a_memoria(ctx->pid, ctx->PC);

            if (strcmp(instruccion, "EXIT") == 0) {
                log_info(logger,"PID %d - instrucción EXIT recibida entonces DESALOJAMOS",ctx->pid);
                pedir_desalojo_al_scheduler(ctx, MOTIVO_EXIT_SUCCESS);
                free(instruccion);
                return; 
            }
            if (strcmp(instruccion, "ERROR") == 0){
                log_error(logger, "PID %d - instrucción ERROR recibida. Desalojo", ctx->pid);
                pedir_desalojo_al_scheduler(ctx, MOTIVO_ERROR_COMUNICACIONES);
                free(instruccion);
                return;
            }
            
            log_info(logger, "PID %d - instrucción a ejecutar: %s", ctx->pid, instruccion);
            log_info(logger, "## PID: %d - FETCH - Program Counter: %d", ctx->pid, ctx->PC);

            
            //DECODE: dividimos en tokens la expresuin
            //ejemplo: SUM AX BX
            char** tokens = string_split(instruccion, " ");
            if (tokens == NULL || tokens[0] == NULL) {
                free(instruccion);
                return;
            }


            //EXECUTE: se ejecuta la instruccion
            uint32_t pc_antes = ctx->PC;  // FIX: guardar antes
            tipo_de_accion accion = ejecutar_instruccion(ctx, tokens);
            
            switch(accion) {
                case CONTINUAR_EJECUCION:
                    if (ctx->PC == pc_antes) {  // FIX: solo incrementar si SET no modificó PC
                        ctx->PC++;
                    }
                    break;

                case LLEGADA_DE_SYSCALL:
                    enviar_contexto_a_memoria(ctx);
                    solicitar_syscall_al_kernel(ctx->pid, tokens);
                    proceso_terminado = true; 
                    break;

                case MUTEX_ENVIADO:
                    enviar_contexto_a_memoria(ctx);
                    proceso_terminado=true;
                    break;

                case LLEGADA_DE_IO:
                    enviar_contexto_a_memoria(ctx); // no estaria funcionando el llegada de syscall para el io asi que creo este case
                    proceso_terminado = true;       
                    break;

                case FINALIZAR_EJECUCION_CPU:
                    log_info(logger, "## PID: %d - Finalizado por EXIT", ctx->pid); 
                    pedir_desalojo_al_scheduler(ctx, MOTIVO_EXIT_SUCCESS);
                    proceso_terminado = true; 
                    break;

                case ERROR_SEGMENTACION:
                    log_error(logger, "## PID: %d - Error de Segmentación", ctx->pid); 
                    pedir_desalojo_al_scheduler(ctx, MOTIVO_SEGMENTATION_FAULT); 
                    proceso_terminado = true; 
                    break;
            }

            string_array_destroy(tokens);
            free(instruccion);
            
            if (!proceso_terminado) {
            int motivo_interrupcion = check_interrupt();
            
            if (motivo_interrupcion != -1) {
                log_info(logger, "Interrupción recibida");
                enviar_contexto_a_memoria(ctx);
                pedir_desalojo_al_scheduler(ctx, (t_motivo_desalojo) motivo_interrupcion);
                proceso_terminado = true;
            }
        }
    }   
}

tipo_de_accion ejecutar_instruccion(t_contexto* ctx, char** tokens) {
    tipo_de_codigo_ins codigo = obtener_codigo(tokens[0]);
    tipo_de_accion accion;
    
    switch (codigo) {
        case INS_NOOP:
            accion = ejecutar_noop();
            return accion;

        case INS_MOV_IN:
            accion = ejecutar_mov_in(ctx, tokens[1]);
            return accion;

        case INS_MOV_OUT:
            accion = ejecutar_mov_out(ctx, tokens[1]);
            return accion;

        case INS_COPY_MEM:
            accion = ejecutar_copy_mem(ctx, tokens[1]);
            return accion;

        case INS_SET:   
            accion = ejecutar_set(ctx, tokens[1], tokens[2]);
            return accion;

        case INS_SUM:
            accion = ejecutar_sum(ctx, tokens[1], tokens[2]);
            return accion;

        case INS_SUB: 
            accion = ejecutar_sub(ctx, tokens[1], tokens[2]);
            return accion;

        case INS_JNZ: 
            accion = ejecutar_jnz(ctx, tokens[1], tokens[2]); 
            return accion;

        case INS_MUTEX_CREATE: 
            accion = ejecutar_mutex_create(ctx, tokens[1]);
            return accion;
        
        case INS_MUTEX_UNLOCK: 
            accion = ejecutar_mutex_unlock(ctx, tokens[1]);
            return accion;

        case INS_MUTEX_LOCK: 
            accion = ejecutar_mutex_lock(ctx, tokens[1]);
            return accion;

        case INS_MEM_ALLOC:
            accion = ejecutar_mem_alloc(ctx);
            return accion;

        case INS_MEM_FREE:
            accion = ejecutar_mem_free(ctx);
            return accion;
            
        case INS_STDOUT:
            accion = ejecutar_stdout(ctx, tokens[1], tokens[2]);
            return accion;

        case INS_STDIN:
            accion = ejecutar_stdin(ctx, tokens[1], tokens[2]);
            return accion;

        case INS_SLEEP:
            accion = ejecutar_sleep(ctx, tokens[1]);
            return accion; // FIJARSE si hay que hacer llegada de syscall

        case INS_INIT_PROC:
            accion = ejecutar_init_proc(ctx);
            return accion;

        case INS_EXIT:
            accion = ejecutar_exit();
            return accion;

        default:
            return ERROR_SEGMENTACION;
    }
    return ERROR_SEGMENTACION;
}


int check_interrupt() {
    int motivo_interrupcion;
    
    int bytes_recibidos = recv(fd_scheduler_interrupciones, &motivo_interrupcion, sizeof(int), MSG_DONTWAIT);
    
    if (bytes_recibidos > 0) {
        return motivo_interrupcion;
    }
    return -1;
}


/*
if(esInstruccionDeMemoria(tokens[0])) {
    uint32_t direccion_fisica = traducir_de_logica_a_fisica(ctx->tabla_de_segmentos, tokens[1]);
if(direccion_fisica=-1) {  
    devolver_contexto_a_memory(ctx);
    DEVOLVER SEG_FAULT a scheduler
}
*/

/*
bool esInstruccionDeMemoria(char* instruccion){
    if((strcpm(instruccion, "MOV IN")==0) || strcpm(instruccion, "COPY MEM")==0 || strcpm(instruccion, "MOV OUT")==0) {
        return true;
    } else {
        return false;
    }
}
*/


            /*
            SI (Source Index o Índice de Origen): Es un registro que guarda una "dirección de memoria de donde vamos a LEER".
            DI (Destination Index o Índice de Destino): Es un registro que guarda una "dirección de memoria a donde vamos a ESCRIBIR".
            Ambos guardan Direcciones Lógicas. Tu CPU tendrá que traducir esa dirección lógica a una dirección física
            (pidiéndole ayuda a sus tablas/memoria) antes de hacer la operación real.
            */
                    

