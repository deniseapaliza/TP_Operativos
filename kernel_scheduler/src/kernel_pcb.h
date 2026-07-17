#ifndef PCB_H
#define PCB_H

//#include "/home/utnso/Desktop/tp-2026-1c-Fuga-de-Memoria/utils/src/utils/protocolos/protocolo.h"

#include "kernel_utils.h"


typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCK,
    SUSP_BLOCK,
    SUSP_READY,
    EXIT
} t_estado;


typedef struct {
    uint32_t pid;
    uint32_t prioridad;
    uint32_t program_counter;
    int tiempo_bloqueo_pendiente;
    t_estado estado;
    t_contexto* contexto;
    uint32_t io_dir_fisica;
    uint32_t io_dir_logica;
    int socket_cpu_asignada;
    int io_tamanio;
    int io_op_pendiente;
    long timestamp_suspension;
    int io_num_segmento;
    int io_offset;

    // para RR
    int tiempo_ejecutado;
    int quantum_id;

    // para IO / bloqueo
    char* recurso_esperando; // mutex o IO

    // para herencia de prioridad
    int prioridad_actual; // la que cambia al heredar
    int prioridad_base;   //la original que nunca cambia
    t_list* mutex_poseidos;

    // para guardar resultado de STDIN cuando el proceso se suspende
    void* io_stdin_buffer;     // contenido leído por STDIN pendiente de escribir
    bool io_stdin_pendiente;  // flag: hay datos esperando ser escritos
} t_pcb;

t_pcb* crear_pcb(int pid, uint32_t prioridad);

char* estado_a_string(t_estado e);
void destruir_pcb(void* elemento);
#endif