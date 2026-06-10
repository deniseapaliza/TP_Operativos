#ifndef CPU_CICLO_DE_INSTRUCCION_H_
#define CPU_CICLO_DE_INSTRUCCION_H_

#include "utils/protocolos/protocolo.h"
#include "instrucciones.h"
#include "cpu_conexiones.h"
#include "cpu_utils.h"


/*typedef enum {
    INS_NOOP,
    INS_SET,
    INS_MOV_IN,
    INS_MOV_OUT,
    INS_SUM,
    INS_SUB,
    INS_JNZ,
    INS_COPY_MEM,
    INS_EXIT,
    INS_MUTEX_CREATE,
    INS_MUTEX_UNLOCK,
    INS_MEM_ALLOC,
    INS_STDOUT,
    INS_STDIN,
    INS_MEM_FREE,
    INS_INIT_PROC,
    INS_MUTEX_LOCK,
    INS_SLEEP
} tipo_de_codigo_ins;*/



tipo_de_accion ejecutar_instruccion(t_contexto* ctx, char** tokens);
void ejecutar_ciclo_instruccion(t_contexto* ctx);
int check_interrupt();
uint32_t traducir_de_logica_a_fisica(t_contexto* ctx, int dir_logica, int limite);

#endif



