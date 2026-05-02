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
// CODIGOS DE OPERACION DE LA IO
// ========================
typedef enum {
    OP_IO_SLEEP,
    OP_IO_STDIN,
    OP_IO_STDOUT,
    OP_IO_FIN
} t_operacion;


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
    t_registros registros; // <--- El "sub-componente"
} t_contexto;



//definición de un protocolo de comunicación
//debe ser enviada por la CPU mediante un socket cuando necesita realizar la etapa de FETCH
typedef struct {
    int pid;
    int pc;
} t_fetch_req;







#endif



