#include "cpu_ciclo_de_instruccion.h"



void ejecutar_ciclo_instruccion(t_contexto* ctx) {
        bool proceso_terminado = false;

        while (!proceso_terminado) {
            // Se pide instruccion
            char* instruccion = pedir_instruccion_a_memoria(ctx->pid, ctx->PC);
            log_info(logger, "## PID: %d - FETCH - PC: %d - %s", ctx->pid, ctx->PC, instruccion);

            
            //divido la instruccion en tokens
            //ejemplo: SUM AX BX
            char** tokens = string_split(instruccion, " ");
            
            //Se analiza el valor de la instruccion
            if (strcmp(tokens[0], "EXIT") == 0) {
                proceso_terminado = true; 
            } else {
                // Llamamos a la función delegada
                ejecutar_instruccion(ctx, tokens);
                ctx->PC++; // Incrementamos PC solo si no fue EXIT
            }

            string_array_destroy(tokens);
            free(instruccion);

            if (check_interrupt()) {
                enviar_contexto_a_memoria(ctx);
                proceso_terminado = true;
            }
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

char* pedir_instruccion_a_memoria(int pid, int pc) {
    // 1. Avisamos qué operación vamos a hacer
    op_code operacion = FETCH_INSTRUCCION;
    send(fd_kernel_memory, &operacion, sizeof(op_code), 0);

    // 2. Enviamos los datos (como espera tu Kernel Memory)
    t_fetch_req req;
    req.pid = pid;
    req.pc = pc;
    send(fd_kernel_memory, &req, sizeof(t_fetch_req), 0);

    // 3. Recibimos el tamaño de la cadena que nos manda Memoria
    int size_instruccion;
    recv(fd_kernel_memory, &size_instruccion, sizeof(int), MSG_WAITALL);

    // 4. Recibimos el texto en sí
    char* instruccion = malloc(size_instruccion);
    recv(fd_kernel_memory, instruccion, size_instruccion, MSG_WAITALL);

    return instruccion; // La CPU ahora libera este malloc cuando termina de usarlo
}



void ejecutar_instruccion(t_contexto* ctx, char** tokens) {
    switch (obtener_codigo(tokens[0])) {
        case INS_NOOP: 
            // No hace nada, solo consume ciclo
            break;
        case INS_SET: 
            ejecutar_set(ctx, tokens[1], atoi(tokens[2])); 
            break;
        case INS_SUM: 
            ejecutar_sum(ctx, tokens[1], tokens[2]); 
            break;
        case INS_SUB: 
            ejecutar_sub(ctx, tokens[1], tokens[2]); 
            break;
        case INS_JNZ: 
            ejecutar_jnz(ctx, tokens[1], atoi(tokens[2])); 
            break;
        case INS_MOV_IN:
            // Lógica: pedir a memoria contenido de dir lógica (SI)
            // ejecutar_mov_in(ctx, tokens[1]); 
            break;
        case INS_MOV_OUT:
            // Lógica: enviar a memoria valor de registro a dir física (DI)
            // ejecutar_mov_out(ctx, tokens[1]); 
            break;
        case INS_COPY_MEM:
            // Lógica: pedir a memoria bytes desde SI y escribir en DI
            break;
        default: 
            log_error(logger, "Instrucción no implementada: %s", tokens[0]);
    }
}





