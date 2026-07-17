#include "kernel_pcb.h"


t_pcb* crear_pcb(int pid, uint32_t prioridad) {
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->pid = pid;

    pcb->prioridad = prioridad;
    pcb->prioridad_actual = prioridad;
    pcb->prioridad_base = prioridad;

    pcb->estado = NEW;
    pcb->program_counter = 0;
    pcb->tiempo_ejecutado = 0;
    pcb->tiempo_bloqueo_pendiente = 0;
    pcb->io_op_pendiente = -1;
    pcb->io_tamanio = 0;       
    pcb->io_dir_fisica = 0;  
    pcb->quantum_id = 0; 

    pcb->contexto = NULL; // FIX: evitar basura en puntero

    pcb->recurso_esperando = NULL;
    pcb->mutex_poseidos = list_create();   
    pcb->socket_cpu_asignada = -1;          
    pcb->timestamp_suspension = 0;

    pcb->io_stdin_buffer   = NULL;
    pcb->io_stdin_pendiente = false;

    return pcb;
}

char* estado_a_string(t_estado e) {
    switch(e) {
        case NEW:        return "NEW";
        case READY:      return "READY";
        case EXEC:       return "EXEC";
        case BLOCK:      return "BLOCK";
        case SUSP_BLOCK: return "SUSP. BLOCK";
        case SUSP_READY: return "SUSP. READY";
        case EXIT:       return "EXIT";
        default:         return "DESCONOCIDO";
    }
}

void destruir_pcb(void* elemento) {
    t_pcb* pcb = (t_pcb*) elemento;

    if (pcb->contexto != NULL) {
        if (pcb->contexto->tabla_de_segmentos != NULL) {
            list_destroy_and_destroy_elements(pcb->contexto->tabla_de_segmentos, free);
        }
        free(pcb->contexto);
    }
    if (pcb->recurso_esperando != NULL) {
        free(pcb->recurso_esperando);
    }
    if (pcb->mutex_poseidos != NULL) {
        list_destroy(pcb->mutex_poseidos);   // solo la lista, NO los mutex compartidos
    }
    if (pcb->io_stdin_buffer != NULL) {
        free(pcb->io_stdin_buffer);
    }
    free(pcb);
}