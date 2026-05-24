#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include <stdint.h>

// ========================
// HANDSHAKE (MODULOS)
// ========================

typedef enum {
    MOD_CPU,
    MOD_KERNEL, //KERNEL SCHEDULER
    MOD_MEMORY,
    MOD_IO,
    MOD_MEMORY_STICK,
    MOD_SWAP
} t_modulo;


typedef enum {
    MOTIVO_EXIT_SUCCESS,
    MOTIVO_SEGMENTATION_FAULT,
    MOTIVO_FIN_DE_QUANTUM,

    MOTIVO_DESALOJO_COMPACTACION,  //este es nuevo
    MOTIVO_DESALOJO_PRIORIDAD      //este tambiene s nuevo, para los de la cola multinivel
    
    //MOTIVO_SYSCALL
} t_motivo_desalojo;


// ========================
// REGISTROS DE LA CPU
// ========================
typedef struct {
    uint8_t AX, BX, CX, DX;
    uint32_t EAX, EBX, ECX, EDX, SI, DI;
} t_registros;


typedef struct {
    int pid;
    uint32_t PC;
    t_registros registros;
} t_contexto;



//definición de un protocolo de comunicación
//debe ser enviada por la CPU mediante un socket cuando necesita realizar la etapa de FETCH
/*
typedef struct {
    int pid;
    int pc;
} t_fetch_req;
*/

// En el .h que comparten o en ambos módulos
typedef struct {
    uint32_t pid;
    uint32_t pc;
} __attribute__((packed)) t_fetch_req;

#endif



