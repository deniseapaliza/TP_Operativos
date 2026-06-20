#include "instrucciones.h"

/* 
DISCLAIMER:
por consigna se asume que los parametros que reciban las instrucciones van a ser apropiados
y los tipos van a matchear con lo que esperen. no se contemplan casos de error.
*/
/*
DISCLAIMER DEL DISCLAIMER: estamos re sobrados y ahora contemplamos todo
*/


tipo_de_codigo_ins obtener_codigo(char* operacion) {
    if (strcmp(operacion, "NOOP") == 0) return INS_NOOP;
    if (strcmp(operacion, "SET") == 0) return INS_SET;
    if (strcmp(operacion, "MOV_IN") == 0) return INS_MOV_IN;
    if (strcmp(operacion, "MOV_OUT") == 0) return INS_MOV_OUT;
    if (strcmp(operacion, "SUM") == 0) return INS_SUM;
    if (strcmp(operacion, "SUB") == 0) return INS_SUB;
    if (strcmp(operacion, "JNZ") == 0) return INS_JNZ;
    if (strcmp(operacion, "COPY_MEM") == 0) return INS_COPY_MEM;
    if (strcmp(operacion, "EXIT") == 0) return INS_EXIT;
    if (strcmp(operacion, "MUTEX_CREATE")==0) return INS_MUTEX_CREATE;
    if (strcmp(operacion, "MEM_ALLOC")==0) return INS_MEM_ALLOC;
    if (strcmp(operacion, "MUTEX_UNLOCK") == 0) return INS_MUTEX_UNLOCK;
    if (strcmp(operacion, "STDOUT") == 0) return INS_STDOUT;
    if (strcmp(operacion, "SLEEP") == 0) return INS_SLEEP;
    if (strcmp(operacion, "STDIN") == 0) return INS_STDIN;
    if (strcmp(operacion, "MEM_FREE") == 0) return INS_MEM_FREE;
    if (strcmp(operacion, "INIT_PROC") == 0) return INS_INIT_PROC;
    if (strcmp(operacion, "MUTEX_LOCK") == 0) return INS_MUTEX_LOCK;
    return -1;
}

//------------------ EJECUCION DE INSTRUCCIONES ----------------------------



//SET (Registro, Valor): Asigna al registro el valor pasado como parámetro.
tipo_de_accion ejecutar_set(t_contexto* ctx, char* nombre_reg, char *valorPasado) {
    // vemos si matchea con los de 8 bits
    uint8_t* reg8 = buscar_registro_8(ctx, nombre_reg);
    if (reg8 != NULL) {
        uint8_t valor = (uint8_t)atoi(valorPasado);
        *reg8 = valor; 
        log_info(logger, "## PID: %d - Ejecutando: SET - %s %s", ctx->pid, nombre_reg, valorPasado);
        return CONTINUAR_EJECUCION;
    }

    // si no estaba debe entrar si o si por aca. en ls vonsigna acallara que se llaman con paarametros validos
    //ignoro el comentario de arriba porque ahora contempla errores asi brillamos!!
    uint32_t* reg32 = buscar_registro_32(ctx, nombre_reg);
    if (reg32 != NULL) {
        uint32_t valor = atoi(valorPasado);
        *reg32 = valor;
        log_info(logger, "## PID: %d - Ejecutando: SET - %s %s", ctx->pid, nombre_reg, valorPasado);
        return CONTINUAR_EJECUCION;
    }
        log_error(logger, "## PID: %d - ERROR: el registro es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    
}


// SUM (Registro Destino, Registro Origen): Suma al Registro Destino el Registro Origen y
// deja el resultado en el Registro Destino.  AX=1    BX= 2   ->   BX=3
tipo_de_accion ejecutar_sum(t_contexto* ctx, char* reg_dest, char* reg_orig) {
    
    //si llegan registros de 8 bits (se) un disclaimer tiene que ser si o si este caso o el presetado
    //a continuacion en el condicional
    uint8_t* reg_orig_de_8 = buscar_registro_8(ctx, reg_orig);
    uint8_t* reg_dest_de_8 = buscar_registro_8(ctx, reg_dest);
    if (reg_orig_de_8 != NULL && reg_dest_de_8 != NULL) {
        *reg_dest_de_8 += *reg_orig_de_8;
    /*    log_info(logger, "## PID: %d - Ejecutando: SUM - %s %s", ctx->pid, reg_orig,reg_dest);*/
        log_info(logger, "## PID: %d - Ejecutando: SUM - %s(%d) + %s(%d) = %d", ctx->pid, reg_orig, *reg_orig_de_8, reg_dest, *reg_dest_de_8 - *reg_orig_de_8, *reg_dest_de_8);
        return CONTINUAR_EJECUCION;
        }

    uint32_t* reg_orig_de_32 = buscar_registro_32 (ctx, reg_orig);
    uint32_t* reg_dest_de_32 = buscar_registro_32 (ctx, reg_dest);
    if(reg_orig_de_32 != NULL && reg_dest_de_32 != NULL){
        *reg_dest_de_32 += *reg_orig_de_32;
     //   log_info(logger, "## PID: %d - Ejecutando: SUM - %s %s", ctx->pid, reg_orig,reg_dest);
         log_info(logger, "## PID: %d - Ejecutando: SUM - %s(%d) + %s(%d) = %d", ctx->pid, reg_orig, *reg_orig_de_32, reg_dest, *reg_dest_de_32 - *reg_orig_de_32, *reg_dest_de_32);
         return CONTINUAR_EJECUCION;
    }
        log_error(logger, "## PID: %d - ERROR: el registro es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    
}
    
//SUB (Registro Destino, Registro Origen): Resta al Registro Destino el Registro Origen
// y deja el resultado en el Registro Destino.
tipo_de_accion ejecutar_sub(t_contexto* ctx, char* reg_dest, char* reg_orig) {
    
    //si llegan registros de 8 bits (se) un disclaimer tiene que ser si o si este caso o el presetado
    //a continuacion en el condicional
    uint8_t* reg_dest_de_8 = buscar_registro_8(ctx, reg_dest);
     uint8_t* reg_orig_de_8 = buscar_registro_8(ctx, reg_orig);
    if (reg_orig_de_8 != NULL && reg_dest_de_8 != NULL) {
        *reg_dest_de_8 -= *reg_orig_de_8;
        log_info(logger, "## PID: %d - Ejecutando: SUB - %s %s", ctx->pid, reg_dest, reg_orig);
        return CONTINUAR_EJECUCION;
    }

    uint32_t* reg_orig_de_32 = buscar_registro_32 (ctx, reg_orig);
    uint32_t* reg_dest_de_32 = buscar_registro_32 (ctx, reg_dest);
    if(reg_orig_de_32){
        *reg_dest_de_32 -= *reg_orig_de_32;
        log_info(logger, "## PID: %d - Ejecutando: SUB - %s %s", ctx->pid, reg_dest, reg_orig);
        return CONTINUAR_EJECUCION;
    }
        log_error(logger, "## PID: %d - ERROR: el registro es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    
}

//JNZ (Registro, Instrucción): Si el valor del registro es distinto de cero, 
//actualiza el program counter al número de instrucción pasada por parámetro.

//Si el valor del registro indicado no es cero, entonces el Program Counter (PC) debe saltar a una instrucción específica
//Jump if Not Zero
tipo_de_accion ejecutar_jnz(t_contexto* ctx, char* registro, char* num_instruccion) { 
    uint32_t nuevo_PC = (uint32_t)atoi(num_instruccion);

    uint8_t* reg_de_8 = buscar_registro_8 (ctx, registro);
    if(reg_de_8 != NULL) {
        if(*reg_de_8 !=0) {
            ctx->PC = nuevo_PC - 1; //porque después el loop principal le suma 1. (solucion momentanea)
            log_info(logger, "## PID: %d - Ejecutando: JNZ - %s %s", ctx->pid, registro, num_instruccion);
            return CONTINUAR_EJECUCION;
        }
    } 
    uint32_t* reg_de_32 = buscar_registro_32 (ctx, registro);
    if(reg_de_32 != NULL) {
        if(*reg_de_32 !=0) {
            ctx->PC = nuevo_PC - 1; //porque después el loop principal le suma 1.
            log_info(logger, "## PID: %d - Ejecutando: JNZ - %s %s", ctx->pid, registro, num_instruccion);
            return CONTINUAR_EJECUCION;
        }
    }
        log_error(logger, "## PID: %d - ERROR: el registro es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
}

/* NO LO USAMOS MAS AL ENVIAR COSAS POR PAQUETE
void enviar_contexto_a_scheduler(t_contexto* ctx) {
    // recibir_contexto del scheduler lee campo por campo
    send(fd_scheduler, &(ctx->pid),           sizeof(int),      0);
    send(fd_scheduler, &(ctx->PC),            sizeof(uint32_t), 0);
    send(fd_scheduler, &(ctx->registros.AX),  sizeof(uint8_t),  0);
    send(fd_scheduler, &(ctx->registros.BX),  sizeof(uint8_t),  0);
    send(fd_scheduler, &(ctx->registros.CX),  sizeof(uint8_t),  0);
    send(fd_scheduler, &(ctx->registros.DX),  sizeof(uint8_t),  0);
    send(fd_scheduler, &(ctx->registros.EAX), sizeof(uint32_t), 0);
    send(fd_scheduler, &(ctx->registros.EBX), sizeof(uint32_t), 0);
    send(fd_scheduler, &(ctx->registros.ECX), sizeof(uint32_t), 0);
    send(fd_scheduler, &(ctx->registros.EDX), sizeof(uint32_t), 0);
    send(fd_scheduler, &(ctx->registros.SI),  sizeof(uint32_t), 0);
    send(fd_scheduler, &(ctx->registros.DI),  sizeof(uint32_t), 0);
}
*/

/*
void enviar_nombre_mutex_a_scheduler(char* nombre) {
    int len = strlen(nombre) + 1;
    send(fd_scheduler, &len,   sizeof(int), 0);
    send(fd_scheduler, nombre, len,         0);
}
*/


//-------------- Instrucciones Syscalls -----------
tipo_de_accion ejecutar_mutex_create(t_contexto* ctx, char* registro) {
    ctx->PC++;
    //enviar_contexto_a_memoria(ctx);

    t_paquete* paquete = crear_paquete(OP_MUTEX_CREATE); 
    empaquetar_contexto(paquete, ctx);
    agregar_a_paquete(paquete, registro, strlen(registro)+1);
            
    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Ejecutando: MUTEX_CREATE - %s", ctx->pid, registro);
    
    return MUTEX_ENVIADO;
}

tipo_de_accion ejecutar_mutex_unlock(t_contexto* ctx, char* registro) {
    ctx->PC++;
    //enviar_contexto_a_memoria(ctx);

    t_paquete* paquete = crear_paquete(OP_MUTEX_UNLOCK);
    empaquetar_contexto(paquete, ctx);
    agregar_a_paquete(paquete, registro, strlen(registro) + 1);
    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Ejecutando: MUTEX_UNLOCK - %s", ctx->pid, registro);

    return MUTEX_ENVIADO;
}

tipo_de_accion ejecutar_mutex_lock(t_contexto* ctx, char* registro) {
    ctx->PC++;
    //enviar_contexto_a_memoria(ctx);

    t_paquete* paquete = crear_paquete(OP_MUTEX_LOCK);
    empaquetar_contexto(paquete, ctx);
    agregar_a_paquete(paquete, registro, strlen(registro) + 1);
    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Ejecutando: MUTEX_LOCK - %s", ctx->pid, registro);

    return MUTEX_ENVIADO;
}

tipo_de_accion ejecutar_sleep(t_contexto* ctx, char* registro) {
    ctx->PC++;
    int tiempo_ms = atoi(registro);

    t_paquete* paquete = crear_paquete(OP_IO_SLEEP);
    empaquetar_contexto(paquete, ctx);
    
    // mandamos el nombre de la interfaz (SLEEP)
    char* nombre_io = "SLEEP";
    agregar_a_paquete(paquete, nombre_io, strlen(nombre_io) + 1);
    
    // mandamos el tiempo
    agregar_a_paquete(paquete, &tiempo_ms, sizeof(int));

    enviar_paquete(paquete, fd_scheduler_procesos);
    log_info(logger, "## PID: %d - Ejecutando: SLEEP - %s", ctx->pid, registro);

    eliminar_paquete(paquete);

    return LLEGADA_DE_IO;
}

tipo_de_accion ejecutar_exit(){
    return FINALIZAR_EJECUCION_CPU;
}

/*
tipo_de_accion ejecutar_stdout(t_contexto* ctx, char* reg_dir, char* reg_tam) {
    ctx->PC++;
    
    uint32_t dir_logica;
    uint8_t* reg8_dir = buscar_registro_8(ctx, reg_dir);
    uint32_t* reg32_dir = buscar_registro_32(ctx, reg_dir);

    if (reg8_dir != NULL) {
        dir_logica = (uint32_t)(*reg8_dir);
    } else if (reg32_dir != NULL) {
        dir_logica = *reg32_dir;
    } else {
        log_error(logger, "## PID: %d - ERROR: el registro de dirección es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    }

    int tamanio;
    uint8_t* reg8_tam = buscar_registro_8(ctx, reg_tam);
    uint32_t* reg32_tam = buscar_registro_32(ctx, reg_tam);

    if (reg8_tam != NULL) {
        tamanio = (int)(*reg8_tam);
    } else if (reg32_tam != NULL) {
        tamanio = (int)(*reg32_tam);
    } else {
        log_error(logger, "## PID: %d - ERROR: el registro de tamaño es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    }

    uint32_t dir_fisica = traducir_de_logica_a_fisica(ctx, dir_logica, tamanio);
    if(dir_fisica == UINT32_MAX) {
        return ERROR_SEGMENTACION;
    }

    t_paquete* paquete = crear_paquete(OP_IO_STDOUT);
    empaquetar_contexto(paquete, ctx);
    char* nombre_io = "STDOUT";
    agregar_a_paquete(paquete, nombre_io, strlen(nombre_io) + 1);
    agregar_a_paquete(paquete, &dir_fisica, sizeof(uint32_t));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    enviar_paquete(paquete, fd_scheduler_procesos); 
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Ejecutando: STDOUT - %s %s", ctx->pid, reg_dir, reg_tam);
    return LLEGADA_DE_IO;
}


tipo_de_accion ejecutar_stdin(t_contexto* ctx, char* reg_dir, char* reg_tam) {
    ctx->PC++;
    
    uint32_t dir_logica;
    uint8_t* reg8_dir = buscar_registro_8(ctx, reg_dir);
    uint32_t* reg32_dir = buscar_registro_32(ctx, reg_dir);

    if (reg8_dir != NULL) {
        dir_logica = (uint32_t)(*reg8_dir);
    } else if (reg32_dir != NULL) {
        dir_logica = *reg32_dir;
    } else {
        log_error(logger, "## PID: %d - ERROR: el registro de dirección es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    }

    int tamanio;
    uint8_t* reg8_tam = buscar_registro_8(ctx, reg_tam);
    uint32_t* reg32_tam = buscar_registro_32(ctx, reg_tam);

    if (reg8_tam != NULL) {
        tamanio = (int)(*reg8_tam);
    } else if (reg32_tam != NULL) {
        tamanio = (int)(*reg32_tam);
    } else {
        log_error(logger, "## PID: %d - ERROR: el registro de tamaño es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    }

    uint32_t dir_fisica = traducir_de_logica_a_fisica(ctx, dir_logica, tamanio);
    if(dir_fisica == UINT32_MAX) {
        return ERROR_SEGMENTACION;
    }

    t_paquete* paquete = crear_paquete(OP_IO_STDIN);
    empaquetar_contexto(paquete, ctx);
    char* nombre_io = "STDIN";
    agregar_a_paquete(paquete, nombre_io, strlen(nombre_io) + 1);
    agregar_a_paquete(paquete, &dir_fisica, sizeof(uint32_t));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Ejecutando: STDIN - %s %s", ctx->pid, reg_dir, reg_tam);
    return LLEGADA_DE_IO; 
}
*/
/*
SOL> EXP valen
tipo_de_accion ejecutar_stdin(t_contexto* ctx, char* reg_dir, char* reg_tam) {
    ctx->PC++;

    uint32_t dir_logica;
    uint8_t* dir8 = buscar_registro_8(ctx, reg_dir);
    if (dir8 != NULL) {
        dir_logica = (uint32_t)(*dir8);
    } else {
        uint32_t* dir32 = buscar_registro_32(ctx, reg_dir);
        if (dir32 == NULL) {
            log_error(logger, "No se pasó un registro de dirección válido.");
            return ERROR_SEGMENTACION;
        }
        dir_logica = *dir32;
    }

    int tamanio;
    uint8_t* tam8 = buscar_registro_8(ctx, reg_tam);
    if (tam8 != NULL) {
        tamanio = (int)(*tam8);
    } else {
        uint32_t* tam32 = buscar_registro_32(ctx, reg_tam);
        if (tam32 == NULL) {
            log_error(logger, "No se pasó un registro de tamaño válido.");
            return ERROR_SEGMENTACION;
        }
        tamanio = (int)(*tam32);
    }

    uint32_t dir_fisica = traducir_de_logica_a_fisica(ctx, dir_logica, tamanio);
    if (dir_fisica == UINT32_MAX)
        return ERROR_SEGMENTACION;

    t_paquete* paquete = crear_paquete(OP_IO_STDIN);
    empaquetar_contexto(paquete, ctx);
    char* nombre_io = "STDIN";
    agregar_a_paquete(paquete, nombre_io, strlen(nombre_io) + 1);
    agregar_a_paquete(paquete, &dir_fisica, sizeof(uint32_t));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Ejecutando: STDIN - %s %s", ctx->pid, reg_dir, reg_tam);
    return LLEGADA_DE_IO;
}*/



//SOL. EXP denise 2
tipo_de_accion ejecutar_stdin(t_contexto* ctx, char* reg_dir, char* reg_tam) {
    ctx->PC++;
    
    uint32_t dir_logica = 0;
    int tamanio = 0;

    // 1. Buscamos punteros a los registros de DIRECCIÓN
    uint8_t* ptr_dir_8 = buscar_registro_8(ctx, reg_dir);
    uint32_t* ptr_dir_32 = buscar_registro_32(ctx, reg_dir);

    // 2. Nos fijamos cuál no es NULL y RECIÉN AHI usamos el asterisco
    if (ptr_dir_8 != NULL) {
        dir_logica = (uint32_t)(*ptr_dir_8);
    } else if (ptr_dir_32 != NULL) {
        dir_logica = *ptr_dir_32;
    } else {
        log_error(logger, "## PID: %d - ERROR: el registro de dirección es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    }

    // 3. Buscamos punteros a los registros de TAMAÑO
    uint8_t* ptr_tam_8 = buscar_registro_8(ctx, reg_tam);
    uint32_t* ptr_tam_32 = buscar_registro_32(ctx, reg_tam);

    if (ptr_tam_8 != NULL) {
        tamanio = (int)(*ptr_tam_8);
    } else if (ptr_tam_32 != NULL) {
        tamanio = (int)(*ptr_tam_32);
    } else {
        log_error(logger, "## PID: %d - ERROR: el registro de tamaño es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    }

    // 4. Traducimos la dirección lógica a física (siempre devuelve uint32_t)
    uint32_t dir_fisica = traducir_de_logica_a_fisica(ctx, dir_logica, tamanio);

    if(dir_fisica == UINT32_MAX)
        return ERROR_SEGMENTACION;

    // 5. Armamos el paquete
    t_paquete* paquete = crear_paquete(OP_IO_STDIN);
    empaquetar_contexto(paquete, ctx);
    char* nombre_io = "STDIN";
    agregar_a_paquete(paquete, nombre_io, strlen(nombre_io) + 1);
    agregar_a_paquete(paquete, &dir_fisica, sizeof(uint32_t)); // <--- SIEMPRE uint32_t
    agregar_a_paquete(paquete, &tamanio, sizeof(int));         // <--- SIEMPRE int
    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Ejecutando: STDIN - %s %s", ctx->pid, reg_dir, reg_tam);
    return LLEGADA_DE_IO; 
}



tipo_de_accion ejecutar_stdout(t_contexto* ctx, char* reg_dir, char* reg_tam) {
    ctx->PC++;

    uint32_t dir_logica = 0;
    int tamanio = 0;

    // 1. Buscamos punteros a los registros de DIRECCIÓN
    uint8_t* ptr_dir_8 = buscar_registro_8(ctx, reg_dir);
    uint32_t* ptr_dir_32 = buscar_registro_32(ctx, reg_dir);

    if (ptr_dir_8 != NULL) {
        dir_logica = (uint32_t)(*ptr_dir_8);
    } else if (ptr_dir_32 != NULL) {
        dir_logica = *ptr_dir_32;
    } else {
        log_error(logger, "## PID: %d - ERROR: el registro de dirección STDOUT es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    }

    // 2. Buscamos punteros a los registros de TAMAÑO
    uint8_t* ptr_tam_8 = buscar_registro_8(ctx, reg_tam);
    uint32_t* ptr_tam_32 = buscar_registro_32(ctx, reg_tam);

    if (ptr_tam_8 != NULL) {
        tamanio = (int)(*ptr_tam_8);
    } else if (ptr_tam_32 != NULL) {
        tamanio = (int)(*ptr_tam_32);
    } else {
        log_error(logger, "## PID: %d - ERROR: el registro de tamaño STDOUT es inválido", ctx->pid);
        return ERROR_SEGMENTACION;
    }

    // 3. Traducimos la dirección lógica a física
    uint32_t dir_fisica = traducir_de_logica_a_fisica(ctx, dir_logica, tamanio);

    if(dir_fisica == UINT32_MAX)
        return ERROR_SEGMENTACION;

    // 4. Armamos el paquete para enviarlo
    t_paquete* paquete = crear_paquete(OP_IO_STDOUT);
    empaquetar_contexto(paquete, ctx);
    char* nombre_io = "STDOUT";
    agregar_a_paquete(paquete, nombre_io, strlen(nombre_io) + 1);
    agregar_a_paquete(paquete, &dir_fisica, sizeof(uint32_t)); 
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: %d - Ejecutando: STDOUT - %s %s", ctx->pid, reg_dir, reg_tam);
    return LLEGADA_DE_IO;
}



tipo_de_accion ejecutar_noop(){
    return CONTINUAR_EJECUCION;
}




//-------------- Instrucciones de Memoria -----------
//TODO
//FALTAN: MOV IN, MOV OUT, COPY MEM, MEM ALLOC, MEM FREE

///lee un valor de la memoria y guarda el registro que le saes por paearmero
//lee de la dir logica
/*
void ejecutar_mov_in(t_contexto* ctx, char* reg, int direccion){
pedir_memoria_a_scheduler(50)
}

tipo_ ejecutar_mov_out(){
    
pedir_memoria_a_scheduler(50)

}

void ejecutar_copy_mem(){
pedir_memoria_a_scheduler(50)
}

void ejecutar_mem_alloc (t_contexto* ctx, ) {
pedir_memoria_a_scheduler(50)
}

*/



tipo_de_accion ejecutar_init_proc(t_contexto* ctx) {
    ctx->PC++;
    return LLEGADA_DE_SYSCALL;
}


tipo_de_accion ejecutar_mem_alloc(t_contexto* ctx) { 
    ctx->PC++;
    return LLEGADA_DE_SYSCALL; 
}



tipo_de_accion ejecutar_mov_in(t_contexto* ctx, char* registro_destino) {
    
    int tamanio = calcular_tamanio_registro(registro_destino);

    uint32_t fisica = traducir_de_logica_a_fisica(ctx, ctx->registros.SI, tamanio);
    if (fisica == UINT32_MAX) {
        return ERROR_SEGMENTACION;
    }

    ///////////////////////
    void* valor_leido = leer_de_memoria(fisica, tamanio);
    if (valor_leido == NULL) {
        return ERROR_SEGMENTACION;
    }
    //////////////////////
    //todo esto lo muevo a una funcion nueva en los utils. cambia la logica ademas
    /*
    int socket_stick = -1;
    int direccion_local = 0;
    for(int i = 0; i < list_size(lista_de_sticks_conectados); i++) {
        t_conexion_stick* stick = list_get(lista_de_sticks_conectados, i);
        if(fisica >= stick->base_fisica && fisica < (stick->base_fisica + stick->tamanio)) {
            socket_stick = stick->socket;
            direccion_local = fisica - stick->base_fisica;
            break;
        }
    }
    
    if (socket_stick == -1) {
        log_error(logger, "MOV_IN: No se encontró stick para dir física %d", fisica);
        return ERROR_SEGMENTACION;
    }


    t_paquete* paquete = crear_paquete(OP_LECTURA);
    agregar_a_paquete(paquete, &direccion_local, sizeof(int));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    enviar_paquete(paquete, socket_stick);
    eliminar_paquete(paquete);
    op_code codigo = recibir_operacion(socket_stick);
    if(codigo != RESPUESTA_DE_LECTURA) {
        return ERROR_SEGMENTACION;
    }
    */
    //t_list* respuesta = recibir_paquete(socket_stick);
    //void* valor_leido = list_get(respuesta, 0);
    if (tamanio == 1) {
        uint8_t* reg8 = buscar_registro_8(ctx, registro_destino);
        *reg8 = *(uint8_t*)valor_leido;
    } else {
        uint32_t* reg32 = buscar_registro_32(ctx, registro_destino);
        *reg32 = *(uint32_t*)valor_leido;
    }
    //list_destroy_and_destroy_elements(respuesta, free);
    free(valor_leido);
    return CONTINUAR_EJECUCION;
    
}



tipo_de_accion ejecutar_mov_out(t_contexto* ctx, char* registro_origen) {
    
    int tamanio = calcular_tamanio_registro(registro_origen);

    uint32_t fisica = traducir_de_logica_a_fisica(ctx, ctx->registros.DI, tamanio);
    if (fisica == UINT32_MAX) {
        return ERROR_SEGMENTACION;
    }

    void* valor_a_enviar; 

    if (tamanio == 1) {
        uint8_t* reg8 = buscar_registro_8(ctx, registro_origen);
        valor_a_enviar = reg8;
    } else {
        uint32_t* reg32 = buscar_registro_32(ctx, registro_origen);
        valor_a_enviar = reg32;
    }

    bool exito = escribir_en_memoria(fisica, valor_a_enviar, tamanio);
    if (!exito) {
        return ERROR_SEGMENTACION;
    }

    /*
    int socket_stick = -1;
    int direccion_local = 0;
    for(int i = 0; i < list_size(lista_de_sticks_conectados); i++) {
        t_conexion_stick* stick = list_get(lista_de_sticks_conectados, i);
        if(fisica >= stick->base_fisica && fisica < (stick->base_fisica + stick->tamanio)) {
            socket_stick = stick->socket;
            direccion_local = fisica - stick->base_fisica;
            break;
        }
    }

    if (socket_stick == -1){
        return ERROR_SEGMENTACION;
    }

    t_paquete* paquete = crear_paquete(OP_ESCRITURA);
    agregar_a_paquete(paquete, &direccion_local, sizeof(int));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    agregar_a_paquete(paquete, valor_a_enviar, tamanio);
    enviar_paquete(paquete, socket_stick);
    eliminar_paquete(paquete);


    op_code codigo = recibir_operacion(socket_stick);
    if(codigo != RESPUESTA_DE_ESCRITURA) return ERROR_SEGMENTACION;
    */

    return CONTINUAR_EJECUCION;
}


//toma si y copia la cantidad de btes de tamaño a la posicion apuntada por di

// "COPY_MEM (Registro Tamaño): Toma la dirección apuntada por el registro SI y 
//copia la cantidad de bytes indicadas en el registro tamaño a la posición de memoria apuntada por el registro DI."

//tokens[1] = un registro (ej: AX) cuyo VALOR indica cuántos bytes copiar (no el tamaño del registro en sí)
//SI = dirección lógica de origen (de donde leer)
//DI = dirección lógica de destino (a donde escribir)
//Es básicamente un MOV_IN + MOV_OUT encadenados: lee N bytes de SI y los escribe en DI.

//INS BYTES 

tipo_de_accion ejecutar_copy_mem(t_contexto* ctx, char* registro_tamanio) {
    int bytes_a_copiar = 0;
    if (calcular_tamanio_registro(registro_tamanio) == 1) {
        bytes_a_copiar = (int) *(buscar_registro_8(ctx, registro_tamanio));
    } else {
        bytes_a_copiar = (int) *(buscar_registro_32(ctx, registro_tamanio));
    }


    uint32_t fisica_SI = traducir_de_logica_a_fisica(ctx, ctx->registros.SI, bytes_a_copiar);
    if (fisica_SI == UINT32_MAX) {
        return ERROR_SEGMENTACION;
    }

    void* valor_leido = leer_de_memoria(fisica_SI, bytes_a_copiar);
    if (valor_leido == NULL){ 
        return ERROR_SEGMENTACION;
    }

    uint32_t fisica_DI = traducir_de_logica_a_fisica(ctx, ctx->registros.DI, bytes_a_copiar);
    if (fisica_DI == UINT32_MAX) {
        free(valor_leido);
        return ERROR_SEGMENTACION;
    }
    bool exito = escribir_en_memoria(fisica_DI, valor_leido, bytes_a_copiar);
    free(valor_leido); 
    if (!exito){
        return ERROR_SEGMENTACION;
    }

    /*
    int socket_stick_lectura = -1;
    int dir_local_lectura = 0;
    for(int i = 0; i < list_size(lista_de_sticks_conectados); i++) {
        t_conexion_stick* stick = list_get(lista_de_sticks_conectados, i);
        if(fisica_SI >= stick->base_fisica && fisica_SI < (stick->base_fisica + stick->tamanio)) {
            socket_stick_lectura = stick->socket;
            dir_local_lectura = fisica_SI - stick->base_fisica;
            break;
        }
    }
    if (socket_stick_lectura == -1) return ERROR_SEGMENTACION;
    t_paquete* paquete_lectura = crear_paquete(OP_LECTURA);
    agregar_a_paquete(paquete_lectura, &dir_local_lectura, sizeof(int));
    agregar_a_paquete(paquete_lectura, &bytes_a_copiar, sizeof(int));
    enviar_paquete(paquete_lectura, socket_stick_lectura);
    eliminar_paquete(paquete_lectura);
    op_code codigo_lectura = recibir_operacion(socket_stick_lectura);
    if(codigo_lectura != RESPUESTA_DE_LECTURA) return ERROR_SEGMENTACION;
    t_list* respuesta = recibir_paquete(socket_stick_lectura);
    void* valor_leido = list_get(respuesta, 0);
    // --- PARTE 2: ESCRITURA HACIA 'DI' ---
    uint32_t fisica_DI = traducir_de_logica_a_fisica(ctx, ctx->registros.DI, bytes_a_copiar);
    if (fisica_DI == UINT32_MAX) {
        list_destroy_and_destroy_elements(respuesta, free);
        return ERROR_SEGMENTACION;
    }
    int socket_stick_escritura = -1;
    int dir_local_escritura = 0;
    for(int i = 0; i < list_size(lista_de_sticks_conectados); i++) {
        t_conexion_stick* stick = list_get(lista_de_sticks_conectados, i);
        if(fisica_DI >= stick->base_fisica && fisica_DI < (stick->base_fisica + stick->tamanio)) {
            socket_stick_escritura = stick->socket;
            dir_local_escritura = fisica_DI - stick->base_fisica;
            break;
        }
    }
    if (socket_stick_escritura == -1) {
        list_destroy_and_destroy_elements(respuesta, free);
        return ERROR_SEGMENTACION;
    }
    t_paquete* paquete_escritura = crear_paquete(OP_ESCRITURA); 
    agregar_a_paquete(paquete_escritura, &dir_local_escritura, sizeof(int));
    agregar_a_paquete(paquete_escritura, &bytes_a_copiar, sizeof(int));
    agregar_a_paquete(paquete_escritura, valor_leido, bytes_a_copiar); 
    enviar_paquete(paquete_escritura, socket_stick_escritura);
    eliminar_paquete(paquete_escritura);
    op_code codigo = recibir_operacion(socket_stick_escritura); 
    if(codigo != RESPUESTA_DE_ESCRITURA) {
        log_error(logger, "La escritura en memoria malió sal.");
        list_destroy_and_destroy_elements(respuesta, free);
        return ERROR_SEGMENTACION; 
    }
    list_destroy_and_destroy_elements(respuesta, free);
    */
    return CONTINUAR_EJECUCION;
}


//al eliminar un segmento recibe como parametro pid e id del segmento a eliminar. y elimino dicha entrada de la tabla de segmentos
//fnalmente marco ese espacio como libre en memoria
//es una syscall... la cpu libera memoria
//pausa por syscall y le envia memfree a escheduler
tipo_de_accion ejecutar_mem_free(t_contexto* ctx){
    ctx->PC++;
    return LLEGADA_DE_SYSCALL;
}


