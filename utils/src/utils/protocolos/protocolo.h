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



#endif