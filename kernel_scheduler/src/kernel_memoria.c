#include "kernel_memoria.h"
 

 // LOS HANDLE SE USAN EN EL CASE DE PAUSAR POR SYSCALL VIENDO DESDE ASHI SE ENTIENDE MAS TALVEZ

void desalojar_todas_las_cpus(void) {
    pthread_mutex_lock(&mutex_cpus);
    for (int i = 0; i < list_size(cpus); i++) {
        t_cpu* cpu = list_get(cpus, i);
        if (!cpu->libre) {
            enviar_interrupcion_cpu(cpu->socket, MOTIVO_DESALOJO_COMPACTACION);
        }
    }
    pthread_mutex_unlock(&mutex_cpus);
}

void handle_mem_alloc(t_pcb* pcb, int id_seg, int tamanio, int socket_cpu) {
    //  le pide al kernel memory que cree el segmente
    const int MAX_INTENTOS = 2;   // 1 alloc + 1 reintento post-compactación deberían bastar
    int intentos = 0;
    
    while (intentos < MAX_INTENTOS) {

    t_paquete* p = crear_paquete(OP_MEM_ALLOC);
    agregar_a_paquete(p, &pcb->pid, sizeof(int));
    agregar_a_paquete(p, &id_seg,   sizeof(int));
    agregar_a_paquete(p, &tamanio,  sizeof(int));

    int resultado;
    pthread_mutex_lock(&mutex_fd_km);
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);
    //  recibir respuesta: 0=OK, -1=sin memoria, -2=necesita compactar
    recv(fd_kernel_memory, &resultado, sizeof(int), MSG_WAITALL);
    pthread_mutex_unlock(&mutex_fd_km);
 
    if (resultado == 0) {
        // FIX: no enviar_contexto_a_cpu; volver a ready y dejar al planificador
        pasar_a_ready(pcb);
        marcar_cpu_libre(socket_cpu);
        return;

    } else if (resultado == -2) {
        log_info(logger, "## Compactación: Se solicitó compactación");

        // FRENAR EL MUNDO: Bloqueamos la barrera para que el corto plazo no envíe más procesos
        pthread_mutex_lock(&mutex_compactacion);

        // FIX: desalojar TODAS las CPUs incluyendo la actual
        pthread_mutex_lock(&mutex_cpus);
        for (int i = 0; i < list_size(cpus); i++) {
            t_cpu* cpu = list_get(cpus, i);
            if (!cpu->libre) {
                enviar_interrupcion_cpu(cpu->socket_interrupciones, MOTIVO_DESALOJO_COMPACTACION);
            }
        }
        pthread_mutex_unlock(&mutex_cpus);

        //Esperar que las cpus se liberen
        while (1) {
            bool todas_libres = true;
            pthread_mutex_lock(&mutex_cpus);
            for (int i = 0; i < list_size(cpus); i++) {
                t_cpu* c = list_get(cpus, i);
                if (c->socket != socket_cpu && !c->libre) {
                    todas_libres = false;
                }
            }
            pthread_mutex_unlock(&mutex_cpus);
            
            if (todas_libres) break;
            usleep(2000);
        }

        //Mandar a compactar
        int confirmacion;
        
        pthread_mutex_lock(&mutex_fd_km);
        op_code cod = COMPACTAR_MEMORIA;
        send(fd_kernel_memory, &cod, sizeof(op_code), 0);
        recv(fd_kernel_memory, &confirmacion, sizeof(int), MSG_WAITALL);
        pthread_mutex_unlock(&mutex_fd_km);

        log_info(logger, "## Fin de compactación");
        pthread_mutex_unlock(&mutex_compactacion);

        // Reintentar
        intentos++;
 
    } else {
        // -1: no hay memoria suficiente → finalizar proceso
        planificador_finalizar_proceso(pcb, socket_cpu, MOTIVO_SEG_FAULT);
        return;
    }
    }
    log_error(logger, "## (%d) MEM_ALLOC: sin espacio aún después de compactar, finalizando", pcb->pid);
    planificador_finalizar_proceso(pcb, socket_cpu, MOTIVO_SEG_FAULT);
}
 
void handle_mem_free(t_pcb* pcb, int id_seg, int socket_cpu) {
    // pedirle al KM que libere el segmento
    t_paquete* p = crear_paquete(OP_MEM_FREE);
    agregar_a_paquete(p, &pcb->pid, sizeof(int));
    agregar_a_paquete(p, &id_seg,   sizeof(int));

    int ok;

    pthread_mutex_lock(&mutex_fd_km);
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);
 
    recv(fd_kernel_memory, &ok, sizeof(int), MSG_WAITALL);
    pthread_mutex_unlock(&mutex_fd_km);

    ver_de_des_suspender_procesos();
    
    // El proceso sigue ejecutando
    
    pasar_a_ready(pcb);
    marcar_cpu_libre(socket_cpu);
    
}