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
                //MOV_IN AX //MOV_IN 15
                //move in, move out, copy mem.     

                /*
                MOV_IN (Registro Datos): Lee el valor de memoria correspondiente a la Dirección Lógica que se encuentra
                en el Registro SI y lo almacena en el Registro Datos.

                c


                MOV_OUT (Registro Datos): Lee el valor del Registro Datos y lo escribe en la dirección física de memoria
                obtenida a partir de la Dirección Lógica almacenada en el Registro DI.


                COPY_MEM (Registro Tamaño): Toma la dirección apuntada por el registro SI y copia la cantidad de bytes
                indicadas en el registro tamaño a la posición de memoria apuntada por el registro DI.

                */



            //PREGUNTAR MAÑANA SI IDENTIFICAR SI ES DE MEMORIA ACA, EN EL DECODE. O EN EL EXECUTE, MAS CONVENEIENTE...
            /*
            if(esInstruccionDeMemoria(tokens[0])) {
                int direccion_fisica = traducir_de_logica_a_fisica(ctx->tabla_de_segmentos, tokens[1]);
                if(direccion_fisica=-1) {  
                    devolver_contexto_a_memory(ctx);
                    DEVOLVER SEG_FAULT a scheduler
                }
            */



                //le pedimos al stick que lea de la direccion fisica
                //guardamos 


            /*
            SI (Source Index o Índice de Origen): Es un registro que guarda una "dirección de memoria de donde vamos a LEER".
            DI (Destination Index o Índice de Destino): Es un registro que guarda una "dirección de memoria a donde vamos a ESCRIBIR".
            Ambos guardan Direcciones Lógicas. Tu CPU tendrá que traducir esa dirección lógica a una dirección física
            (pidiéndole ayuda a sus tablas/memoria) antes de hacer la operación real.
            */
                    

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

                case MUTEX_ENVIADO:
                    proceso_terminado=true;
                    break;

                case LLEGADA_DE_IO:
                    enviar_contexto_a_memoria(ctx); // no estaria funcionando el llegada de syscall para el io asi que creo este case
                    proceso_terminado = true;       
                    break;

                case FINALIZAR_PROCESO_CPU:
                    log_info(logger, "## PID: %d - Finalizado por EXIT", ctx->pid);
                    enviar_contexto_a_memoria(ctx);
                    pedir_desalojo_al_scheduler(ctx, MOTIVO_EXIT_SUCCESS);
                    proceso_terminado = true;
                    break;

                case ERROR_SEGMENTACION:
                    log_error(logger, "## PID: %d - Error de Segmentación", ctx->pid);
                    enviar_contexto_a_memoria(ctx);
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
    
    switch (codigo) {
        case INS_NOOP:
            return CONTINUAR_EJECUCION;
            break;

        case INS_MOV_IN:
            //ejecutar_mov_in(ctx, tokens[1]);
            return CONTINUAR_EJECUCION;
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
            return MUTEX_ENVIADO;
            break;
        
        case INS_MUTEX_UNLOCK: 
            ejecutar_mutex_unlock(ctx, tokens[1]);
            return MUTEX_ENVIADO;
            break;
            
        case INS_MEM_ALLOC: //para check3
            ctx->PC++;
            return LLEGADA_DE_SYSCALL;
        case INS_STDOUT:
            ejecutar_stdout(ctx, tokens[1], tokens[2]);
            return LLEGADA_DE_IO;
            break;
        case INS_STDIN:
            ejecutar_stdin(ctx, tokens[1], tokens[2]);
            return LLEGADA_DE_IO;
            break;
        case INS_INIT_PROC:
            ctx->PC++;   // ENTRA EN UN BUCLE ETERNO SI NO SE CREARON 1100 PROCESOS CUANDO CORRI EL ARCHIVO NUEVO
            return LLEGADA_DE_SYSCALL;
        case INS_MEM_FREE: //para check3
            ctx->PC++;
            return LLEGADA_DE_SYSCALL;
        case INS_MUTEX_LOCK: 
            ejecutar_mutex_lock(ctx, tokens[1]);
            return MUTEX_ENVIADO;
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
    return ERROR_SEGMENTACION;
}


int check_interrupt() {
    int motivo_interrupcion;
    
    int bytes_recibidos = recv(fd_scheduler, &motivo_interrupcion, sizeof(int), MSG_DONTWAIT);
    
    if (bytes_recibidos > 0) {
        return motivo_interrupcion;
    }
    return -1;
}

/*
bool esInstruccionDeMemoria(char* instruccion){
    if((strcpm(instruccion, "MOV IN")==0) || strcpm(instruccion, "COPY MEM")==0 || strcpm(instruccion, "MOV OUT")==0) {
        return true;
    } else {
        return false;
    }
}
*/


int traducir_de_logica_a_fisica(t_contexto* ctx, int dir_logica, int tamanio) {
    t_list* tabla = ctx->tabla_de_segmentos;

    int num_segmento = dir_logica / TAM_MAX_SEGMENTO_GLOBAL;
    int desplazamiento = dir_logica % TAM_MAX_SEGMENTO_GLOBAL;

    t_segmento* segmento_real = NULL;

    for (int i = 0; i < list_size(tabla); i++) {
        t_segmento* seg_actual = list_get(tabla, i);
        if (seg_actual->id_segmento == num_segmento) {
            segmento_real = seg_actual;
            break;
        }
    }

   //para el segmentation Fault :o
    if (segmento_real == NULL) {
        return -1;
    }
    if ((desplazamiento + tamanio) > segmento_real->limite) { 
        return -1;
    }

    int direccion_fisica = segmento_real->base + desplazamiento;

    return direccion_fisica;
}




























