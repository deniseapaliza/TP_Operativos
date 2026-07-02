#include "memory_sticks.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/*
 * Dado una dirección física global, devuelve el stick que la contiene
 * y setea base_stick_out con la base global de ese stick.
 */
t_info_stick* obtener_stick_para_dir(uint32_t dir_fisica, int* base_stick_out) {
    pthread_mutex_lock(&mutex_sticks);
    int base_acum = 0;
    for (int i = 0; i < list_size(lista_sticks_disponibles); i++) {
        t_info_stick* s = list_get(lista_sticks_disponibles, i);
        if (dir_fisica >= base_acum && dir_fisica < base_acum + s->tamanio) {
            *base_stick_out = dir_fisica - base_acum;  // ← offset local, no la base
            pthread_mutex_unlock(&mutex_sticks);
            return s;
        }
        base_acum += s->tamanio;
    }
    pthread_mutex_unlock(&mutex_sticks);
    log_error(logger, "Dirección física %d no pertenece a ningún stick", dir_fisica);
    return NULL;
}
/*
 * Abre conexión al stick, hace handshake, lee `tamanio` bytes desde `dir_local`.
 * Devuelve buffer con los datos (caller debe liberarlo), o NULL si falla.
 */
void* leer_de_stick(t_info_stick* stick, int dir_local, int tamanio) {
    pthread_mutex_lock(&stick->mutex_fd);
    
    // FIX: lazy connection — abrir solo si no existe
    if (stick->fd_conexion == -1) {
        stick->fd_conexion = crear_conexion(stick->ip, stick->puerto);
        if (stick->fd_conexion == -1) {
            pthread_mutex_unlock(&stick->mutex_fd);
            log_error(logger, "leer_de_stick: no se pudo conectar a %s:%s", stick->ip, stick->puerto);
            return NULL;
        }
        t_modulo mi_id = MOD_MEMORY;
        send(stick->fd_conexion, &mi_id, sizeof(t_modulo), 0);
    }

    t_paquete* paquete = crear_paquete(OP_LECTURA);
    agregar_a_paquete(paquete, &dir_local, sizeof(int));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    enviar_paquete(paquete, stick->fd_conexion);
    eliminar_paquete(paquete);

    op_code cod = recibir_operacion(stick->fd_conexion);
    if(cod != RESPUESTA_DE_LECTURA) { 
        pthread_mutex_unlock(&stick->mutex_fd);
        return NULL; 
    }

    t_list* respuesta = recibir_paquete(stick->fd_conexion);
    void* buffer_recibido = list_get(respuesta, 0);
    
    void* buffer_final = malloc(tamanio);
    memcpy(buffer_final, buffer_recibido, tamanio);
    
    list_destroy_and_destroy_elements(respuesta, free);
    pthread_mutex_unlock(&stick->mutex_fd);

    return buffer_final;
}

/*
 * Abre conexión al stick, hace handshake, escribe `tamanio` bytes en `dir_local`.
 */
void escribir_en_stick(t_info_stick* stick, int dir_local, void* datos, int tamanio) {
    pthread_mutex_lock(&stick->mutex_fd);
    
    // FIX: lazy connection
    if (stick->fd_conexion == -1) {
        stick->fd_conexion = crear_conexion(stick->ip, stick->puerto);
        if (stick->fd_conexion == -1) {
            pthread_mutex_unlock(&stick->mutex_fd);
            log_error(logger, "escribir_en_stick: no se pudo conectar a %s:%s", stick->ip, stick->puerto);
            return;
        }
        t_modulo mi_id = MOD_MEMORY;
        send(stick->fd_conexion, &mi_id, sizeof(t_modulo), 0);
    }

    t_paquete* paquete = crear_paquete(OP_ESCRITURA);
    agregar_a_paquete(paquete, &dir_local, sizeof(int));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    agregar_a_paquete(paquete, datos, tamanio);
    enviar_paquete(paquete, stick->fd_conexion);
    eliminar_paquete(paquete);
    
    op_code resp = recibir_operacion(stick->fd_conexion);
    if(resp != RESPUESTA_DE_ESCRITURA) {
        log_error(logger, "Error escribiendo en el stick");
    }
    
    pthread_mutex_unlock(&stick->mutex_fd);
}

void* leer_fisico(uint32_t dir_fisica, int tamanio) {
    void* buffer = malloc(tamanio);
    int leido = 0;
    uint32_t dir_act = dir_fisica;

    while (leido < tamanio) {
        int offset_local;
        t_info_stick* stick = obtener_stick_para_dir(dir_act, &offset_local);
        if (!stick) {
            log_error(logger, "Lectura inválida. Dirección física %u fuera de cualquier stick", dir_act);

            free(buffer);
            return NULL;
        }

        int disponible = stick->tamanio - offset_local;
        int leer_ahora = MIN(tamanio - leido, disponible);

        void* chunk = leer_de_stick(stick, offset_local, leer_ahora);

        if (!chunk) {
            log_error(logger, "Error leyendo stick en dirección %u", dir_act);

            free(buffer);
            return NULL;
        }
        memcpy((char*)buffer + leido, chunk, leer_ahora);
        free(chunk);

        leido += leer_ahora;
        dir_act += leer_ahora;
    }

    return buffer;
}

/*
 * Escribe `tamanio` bytes de `datos` a partir de `dir_fisica` (puede abarcar varios sticks).
 */
void escribir_fisico(uint32_t dir_fisica, void* datos, int tamanio) {
    int escrito = 0;
    uint32_t dir_act = dir_fisica;

    while (escrito < tamanio) {
        int offset_local;
        t_info_stick* stick = obtener_stick_para_dir(dir_act, &offset_local);
        if (!stick) {
            log_error(logger, "Escritura inválida. Dirección física %u fuera de cualquier stick", dir_act);
            return;
        }
        int disponible   = stick->tamanio - offset_local;
        int escribir_ahora = MIN(tamanio - escrito, disponible);

        escribir_en_stick(stick, offset_local, (char*)datos + escrito, escribir_ahora);

        escrito += escribir_ahora;
        dir_act += escribir_ahora;
    }
}
