#ifndef CPU_CICLO_DE_INSTRUCCION_H_
#define CPU_CICLO_DE_INSTRUCCION_H_

#include "utils/protocolos/protocolo.h"
#include "instrucciones.h"
#include "cpu_conexiones.h"
#include "cpu_utils.h"

extern int fd_scheduler;     
extern int fd_kernel_memory; 
extern t_log* logger;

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

typedef enum {
    CONTINUAR_EJECUCION,
    LLEGADA_DE_SYSCALL,
    LLEGADA_DE_IO,
    FINALIZAR_PROCESO,
    ERROR_SEGMENTACION,
    MUTEX_ENVIADO 
} tipo_de_accion; 

tipo_de_accion ejecutar_instruccion(t_contexto* ctx, char** tokens);
void ejecutar_ciclo_instruccion(t_contexto* ctx);
bool check_interrupt();


#endif



