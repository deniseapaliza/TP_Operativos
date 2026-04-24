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

// ========================
// CODIGOS DE OPERACION GENERALES
// ========================
typedef enum {
    MENSAJE = 1,
    PAQUETE,
    INICIAR_ESTRUCTURAS_MEMORIA,
    
    INIT_PROC = 100 ,
    FETCH_INSTRUCCION,
    PEDIR_ESPACIO_LIBRE,
    LEER_MEMORIA,
    ESCRIBIR_MEMORIA
} op_code;

// ========================
// CODIGOS DE OPERACION DE LA IO
// ========================
typedef enum {
    OP_IO_SLEEP,
    OP_IO_STDIN,
    OP_IO_STDOUT,
    OP_IO_FIN,
} t_operacion;

// ========================
// REGISTROS DE LA CPU
// ========================

typedef struct {
    int pid;
    uint32_t PC;
    uint8_t AX;
    uint8_t BX;
    uint8_t CX;
    uint8_t DX;
    uint32_t EAX;
    uint32_t EBX;
    uint32_t ECX;
    uint32_t EDX;
    uint32_t SI;
    uint32_t DI;
} t_contexto;

#endif