#ifndef CPU_UTILS_H
#define CPU_UTILS_H

#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#include <errno.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include<assert.h>

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/string.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"


extern t_log* logger;
extern t_list* lista_de_sticks_conectados;
extern t_log* logger;

extern int fd_scheduler_procesos;
extern int fd_scheduler_interrupciones;
//extern int fd_scheduler;
extern int fd_kernel_memory;
extern int fd_memory_stick;


extern int id_cpu;
extern t_config* config;

extern int TAM_MAX_SEGMENTO_GLOBAL;


typedef enum {
    CONTINUAR_EJECUCION,
    LLEGADA_DE_SYSCALL,
    LLEGADA_DE_IO,
    FINALIZAR_EJECUCION_CPU,
    ERROR_SEGMENTACION,
    MUTEX_ENVIADO 
} tipo_de_accion; 




typedef enum {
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
} tipo_de_codigo_ins;



//------------------ BUSQUEDA DE REGISTROS ----------------------------
uint8_t* buscar_registro_8(t_contexto* ctx, char* nombre);
uint32_t* buscar_registro_32(t_contexto* ctx, char* nombre);



typedef struct {
    int socket;
    int base_fisica;
    int tamanio;
} t_conexion_stick;

void empaquetar_contexto(t_paquete* paquete, t_contexto* ctx);

int calcular_tamanio_registro(char* registro);

uint32_t traducir_de_logica_a_fisica(t_contexto* ctx, int dir_logica, int tamanio);

bool escribir_en_memoria(uint32_t fisica_inicial, void* valor_a_escribir, int tamanio_total);

void* leer_de_memoria(uint32_t fisica_inicial, int tamanio_total);


#endif







