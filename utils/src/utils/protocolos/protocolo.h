#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include <stdint.h>
#include <commons/collections/list.h>
#include <commons/bitarray.h>
#include <commons/process.h>

// ========================
// HANDSHAKE (MODULOS)
// ========================

typedef enum {
    MOD_CPU_PROCESOS,
    MOD_KERNEL, //KERNEL SCHEDULER
    MOD_CPU_INTERRUPCIONES,
    MOD_MEMORY,
    MOD_IO,
    MOD_MEMORY_STICK,
    MOD_SWAP,
    MOD_KERNEL_NOTIFICACIONES
} t_modulo;

typedef enum {
    MOTIVO_EXIT_SUCCESS,
    MOTIVO_SEGMENTATION_FAULT,
    MOTIVO_DESALOJO_COMPACTACION,
    MOTIVO_ERROR_COMUNICACIONES,  //este es nuevo
    MOTIVO_FIN_DE_QUANTUM,
    MOTIVO_DESALOJO_PRIORIDAD,    //este tambiene s nuevo, para los de la cola multinivel
    //MOTIVO_SYSCALL
} t_motivo_desalojo;

// ========================
// REGISTROS DE LA CPU
// ========================
typedef struct {
    uint8_t AX, BX, CX, DX;
    uint32_t EAX, EBX, ECX, EDX, SI, DI;
} t_registros;

/* ================================================================
 * NUEVO (check 3): representación de un segmento en la tabla
 * base    = dirección física global donde arranca el segmento
 * limite  = tamaño en bytes del segmento
 * ================================================================ */
typedef struct {
    int id_segmento;
    int base;     
    int limite;
} t_segmento;

typedef struct {
    int pid;
    uint32_t PC;
    t_registros registros;
    t_list* tabla_de_segmentos;
} t_contexto;

// En el .h que comparten o en ambos módulos
typedef struct {
    uint32_t pid;
    uint32_t pc;
} __attribute__((packed)) t_fetch_req;

#endif
