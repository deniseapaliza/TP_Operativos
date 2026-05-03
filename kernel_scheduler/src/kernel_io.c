#include "kernel_io.h"

// Helpers internos

t_io_interfaz* buscar_interfaz_por_nombre(char* nombre_buscado) {
    bool coincide(void* elem) {
        return string_equals_ignore_case(((t_io_interfaz*)elem)->nombre, nombre_buscado);
    }
    pthread_mutex_lock(&mutex_lista_io);
    t_io_interfaz* io = list_find(lista_interfaces_io, coincide);
    pthread_mutex_unlock(&mutex_lista_io);
    return io;
}
 
// Encola el pcb, manda la petición solo si es el primero en la cola.
// La función de envío concreta se pasa como callback para no repetir el lock.
static void encolar_y_despachar_si_primero(t_io_interfaz* io, t_pcb* pcb,
                                            void (*fn_enviar)(t_io_interfaz*, t_pcb*)) {
    pthread_mutex_lock(&io->mutex_cola);
    queue_push(io->cola_espera, pcb);
    if (queue_size(io->cola_espera) == 1)
        fn_enviar(io, pcb);
    pthread_mutex_unlock(&io->mutex_cola);
}
 
// Despacha la siguiente petición al módulo IO (se llama después de hacer pop en FIN_IO).
void despachar_siguiente_en_io(t_io_interfaz* io) {
    pthread_mutex_lock(&io->mutex_cola);
    if (!queue_is_empty(io->cola_espera)) {
        t_pcb* siguiente = queue_peek(io->cola_espera);
 
        if (string_equals_ignore_case(io->nombre, "SLEEP")) {
            enviar_io_sleep(io->socket_cliente, siguiente->pid,
                            siguiente->tiempo_bloqueo_pendiente);
 
        } else if (string_equals_ignore_case(io->nombre, "STDIN")) {
            enviar_io_stdin(io->socket_cliente, siguiente->pid,
                            siguiente->io_tamanio);
 
        } else { // STDOUT
            void* buf = solicitar_lectura_kernel_memory(siguiente->pid,
                                                        siguiente->io_dir_logica,
                                                        siguiente->io_tamanio);
            if (buf != NULL) {
                enviar_io_stdout(io->socket_cliente, siguiente->pid,
                                 buf, siguiente->io_tamanio);
                free(buf);
            }
        }
    }
    pthread_mutex_unlock(&io->mutex_cola);
}

// Handlers de syscall
void handle_io_sleep(int socket) {
    t_contexto* ctx       = recibir_contexto(socket);
    char*       nombre_io = recibir_string(socket);
    int         tiempo_ms = recibir_entero(socket);
 
    log_info(logger, "## (%d) - Solicitó syscall: SLEEP", ctx->pid);
 
    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
    if (pcb == NULL) {
        log_error(logger, "## (%d) PCB no encontrado", ctx->pid);
        goto cleanup_sleep;
    }
    actualizar_contexto_en_pcb(pcb, ctx);
 
    t_io_interfaz* io = buscar_interfaz_por_nombre(nombre_io);
    if (io == NULL) {
        log_error(logger, "## (%d) Interfaz '%s' no encontrada. Finalizando.", pcb->pid, nombre_io);
        pasar_a_exit(pcb);
        goto liberar_cpu_sleep;
    }
 
    pcb->estado                   = BLOCK;
    pcb->tiempo_bloqueo_pendiente = tiempo_ms;
    log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);
 
    void enviar_sleep(t_io_interfaz* dst, t_pcb* p) {
        enviar_io_sleep(dst->socket_cliente, p->pid, p->tiempo_bloqueo_pendiente);
    }
    encolar_y_despachar_si_primero(io, pcb, enviar_sleep);
 
liberar_cpu_sleep:
    sem_post(&sem_cpu_libre);
cleanup_sleep:
    free(nombre_io);
    destruir_contexto(ctx);
}
 
void handle_io_stdin(int socket) {
    t_contexto* ctx        = recibir_contexto(socket);
    char*       nombre_io  = recibir_string(socket);
    int         tamanio    = recibir_entero(socket);
    uint32_t    dir_logica = (uint32_t)recibir_entero(socket);
 
    log_info(logger, "## (%d) - Solicitó syscall: STDIN", ctx->pid);
 
    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
    if (pcb == NULL) {
        log_error(logger, "## (%d) PCB no encontrado", ctx->pid);
        goto cleanup_stdin;
    }
    actualizar_contexto_en_pcb(pcb, ctx);
 
    t_io_interfaz* io = buscar_interfaz_por_nombre(nombre_io);
    if (io == NULL) {
        log_error(logger, "## (%d) Interfaz '%s' no encontrada. Finalizando.", pcb->pid, nombre_io);
        pasar_a_exit(pcb);
        goto liberar_cpu_stdin;
    }
 
    pcb->estado        = BLOCK;
    pcb->io_tamanio    = tamanio;
    pcb->io_dir_logica = dir_logica;
    log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);
 
    void enviar_stdin(t_io_interfaz* dst, t_pcb* p) {
        enviar_io_stdin(dst->socket_cliente, p->pid, p->io_tamanio);
    }
    encolar_y_despachar_si_primero(io, pcb, enviar_stdin);
 
liberar_cpu_stdin:
    sem_post(&sem_cpu_libre);
cleanup_stdin:
    free(nombre_io);
    destruir_contexto(ctx);
}

void handle_io_stdout(int socket) {
    t_contexto* ctx        = recibir_contexto(socket);
    char*       nombre_io  = recibir_string(socket);
    uint32_t    dir_logica = (uint32_t)recibir_entero(socket);
    int         tamanio    = recibir_entero(socket);
 
    log_info(logger, "## (%d) - Solicitó syscall: STDOUT", ctx->pid);
 
    t_pcb* pcb = buscar_pcb_por_pid(ctx->pid);
    if (pcb == NULL) {
        log_error(logger, "## (%d) PCB no encontrado", ctx->pid);
        goto cleanup_stdout;
    }
    actualizar_contexto_en_pcb(pcb, ctx);
 
    t_io_interfaz* io = buscar_interfaz_por_nombre(nombre_io);
    if (io == NULL) {
        log_error(logger, "## (%d) Interfaz '%s' no encontrada. Finalizando.", pcb->pid, nombre_io);
        pasar_a_exit(pcb);
        goto liberar_cpu_stdout;
    }
 
    // El KS pide los bytes al KM antes de mandárselos a la IO
    void* buffer = solicitar_lectura_kernel_memory(pcb->pid, dir_logica, tamanio);
    if (buffer == NULL) {
        log_error(logger, "## (%d) Error al leer memoria para STDOUT. Finalizando.", pcb->pid);
        pasar_a_exit(pcb);
        goto liberar_cpu_stdout;
    }
 
    pcb->estado        = BLOCK;
    pcb->io_tamanio    = tamanio;
    pcb->io_dir_logica = dir_logica;
    log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);
 
    pthread_mutex_lock(&io->mutex_cola);
    queue_push(io->cola_espera, pcb);
    if (queue_size(io->cola_espera) == 1)
        enviar_io_stdout(io->socket_cliente, pcb->pid, buffer, tamanio);
    pthread_mutex_unlock(&io->mutex_cola);
 
    free(buffer);
 
liberar_cpu_stdout:
    sem_post(&sem_cpu_libre);
cleanup_stdout:
    free(nombre_io);
    destruir_contexto(ctx);
}

void handle_io_fin(int socket, t_io_interfaz* io_conectada) {
    if (io_conectada == NULL) {
        log_error(logger, "FIN_IO recibido pero no hay IO asociada al socket");
        return;
    }
 
    int pid_terminado = recibir_entero(socket);
    log_info(logger, "## (%d) finalizó IO y pasa a READY / SUSP. READY", pid_terminado);
 
    // Sacar el proceso que terminó la IO
    pthread_mutex_lock(&io_conectada->mutex_cola);
    t_pcb* pcb_despertado = queue_pop(io_conectada->cola_espera);
    pthread_mutex_unlock(&io_conectada->mutex_cola);
 
    if (pcb_despertado == NULL || (int)pcb_despertado->pid != pid_terminado) {
        log_error(logger, "FIN_IO: PID %d no coincide con el frente de la cola", pid_terminado);
        return;
    }
 
    // Si fue STDIN: la IO devuelve los bytes leídos → el KS los escribe en KM
    if (string_equals_ignore_case(io_conectada->nombre, "STDIN")) {
        int bytes;
        void* datos = recibir_buffer(&bytes, socket); 
        solicitar_escritura_kernel_memory(pcb_despertado->pid, pcb_despertado->io_dir_logica, datos, bytes);
        free(datos);
    }
    // STDOUT y SLEEP: no requieren acción extra en FIN_IO
 
    // Pasar a READY
    pcb_despertado->estado = READY;
    log_info(logger, "## (%d) Pasa del estado BLOCK al estado READY", pcb_despertado->pid);
 
    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(cola_ready, pcb_despertado);
    pthread_mutex_unlock(&mutex_cola_ready);
    sem_post(&sem_procesos_ready);
 
    // Despachar el siguiente en la cola de esta IO
    despachar_siguiente_en_io(io_conectada);
}

// Envío de peticiones a los módulos IO
void enviar_io_sleep(int socket_io, int pid, int tiempo_ms) {
    t_paquete* p = crear_paquete();
    p->codigo_operacion = PETICION_IO_SLEEP;
    agregar_a_paquete(p, &pid,       sizeof(int));
    agregar_a_paquete(p, &tiempo_ms, sizeof(int));
    enviar_paquete(p, socket_io);
    eliminar_paquete(p);
}
 
void enviar_io_stdin(int socket_io, int pid, int tamanio) {
    t_paquete* p = crear_paquete();
    p->codigo_operacion = PETICION_IO_STDIN;
    agregar_a_paquete(p, &pid,     sizeof(int));
    agregar_a_paquete(p, &tamanio, sizeof(int));
    enviar_paquete(p, socket_io);
    eliminar_paquete(p);
}
 
void enviar_io_stdout(int socket_io, int pid, void* buffer, int tamanio) {
    t_paquete* p = crear_paquete();
    p->codigo_operacion = PETICION_IO_STDOUT;
    agregar_a_paquete(p, &pid,     sizeof(int));
    agregar_a_paquete(p, &tamanio, sizeof(int));
    agregar_a_paquete(p, buffer,   tamanio);
    enviar_paquete(p, socket_io);
    eliminar_paquete(p);
}

// Comunicación con Kernel Memory

void* solicitar_lectura_kernel_memory(int pid, uint32_t dir_logica, int tamanio) {
    t_paquete* p = crear_paquete();
    p->codigo_operacion = LEER_MEMORIA;
    agregar_a_paquete(p, &pid,        sizeof(int));
    agregar_a_paquete(p, &dir_logica, sizeof(uint32_t));
    agregar_a_paquete(p, &tamanio,    sizeof(int));
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);
 
    void* buffer = NULL;
    recibir_buffer(fd_kernel_memory, &buffer); // ajustá según tu protocolo
    return buffer;
}
 
void solicitar_escritura_kernel_memory(int pid, uint32_t dir_logica, void* datos, int tamanio) {
    t_paquete* p = crear_paquete();
    p->codigo_operacion = ESCRIBIR_MEMORIA;
    agregar_a_paquete(p, &pid,        sizeof(int));
    agregar_a_paquete(p, &dir_logica, sizeof(uint32_t));
    agregar_a_paquete(p, &tamanio,    sizeof(int));
    agregar_a_paquete(p, datos,       tamanio);
    enviar_paquete(p, fd_kernel_memory);
    eliminar_paquete(p);
 
    // Esperar confirmación del KM
    int ok;
    recv(fd_kernel_memory, &ok, sizeof(int), MSG_WAITALL);
}