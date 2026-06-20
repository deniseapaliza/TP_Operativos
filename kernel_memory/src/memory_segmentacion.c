#include "memory_segmentacion.h"

static bool comparar_huecos_por_base(void* a, void* b) {
    return ((t_hueco*)a)->base < ((t_hueco*)b)->base;
}

t_hueco* buscar_best_fit(int tamanio) {
    t_hueco* elegido = NULL;
    for (int i = 0; i < list_size(huecos_libres); i++) {
        t_hueco* h = list_get(huecos_libres, i);
        if (h->tamanio < tamanio) continue;
        if (elegido == NULL || h->tamanio < elegido->tamanio)
            elegido = h;
    }
    return elegido;
}
 
t_hueco* buscar_worst_fit(int tamanio) {
    t_hueco* elegido = NULL;
    for (int i = 0; i < list_size(huecos_libres); i++) {
        t_hueco* h = list_get(huecos_libres, i);
        if (h->tamanio < tamanio) continue;
        if (elegido == NULL || h->tamanio > elegido->tamanio)
            elegido = h;
    }
    return elegido;
}
 
t_hueco* seleccionar_hueco(int tamanio) {
    char* estrategia = config_get_string_value(config, "ALLOCATION_STRATEGY");
    if (strcmp(estrategia, "BEST") == 0)
        return buscar_best_fit(tamanio);
    else
        return buscar_worst_fit(tamanio);
}

/*Recorre la tabla de segmentos de un proceso buscando por id.
 El caller debe tener mutex_procesos tomado.*/
t_segmento* buscar_segmento(t_proceso_memoria* p, int id_seg) {
    for (int i = 0; i < list_size(p->contexto.tabla_de_segmentos); i++) {
        t_segmento* s = list_get(p->contexto.tabla_de_segmentos, i);
        if (s->id_segmento == id_seg) 
            return s;
    }
    return NULL;
}

/* cuando un proceso ejecuta MEM_FREE, 
  hay que sacar el segmento de la tabla del proceso y 
 devolver ese espacio a la lista de huecos libres. Sin esto la memoria solo crece y nunca se recupera espacio. */
int eliminar_segmento(int pid, int id_seg) {

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);
    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID %d no encontrado al eliminar segmento %d", pid, id_seg);
        return -1;
    }

    /* Buscar el segmento por id */
    int idx = -1;
    t_segmento* seg = NULL;
    for (int i = 0; i < list_size(p->contexto.tabla_de_segmentos); i++) {
        t_segmento* s = list_get(p->contexto.tabla_de_segmentos, i);
        if (s->id_segmento == id_seg) { seg = s; idx = i; break; }
    }
    if (seg == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID %d: segmento %d no existe", pid, id_seg);
        return -1;
    }

    int base_liberada    = seg->base;
    int tamanio_liberado = seg->limite;

    list_remove_and_destroy_element(p->contexto.tabla_de_segmentos, idx, free);
    pthread_mutex_unlock(&mutex_procesos);

    /* Devolver el espacio y fusionar huecos adyacentes */
    pthread_mutex_lock(&mutex_huecos);
    t_hueco* nuevo_hueco    = malloc(sizeof(t_hueco));
    nuevo_hueco->base       = base_liberada;
    nuevo_hueco->tamanio    = tamanio_liberado;
    list_add(huecos_libres, nuevo_hueco);
    fusionar_huecos_adyacentes();   /* ordena + fusiona */
    pthread_mutex_unlock(&mutex_huecos);

    log_info(logger, "PID %d: segmento %d eliminado (base=%d, limite=%d)", pid, id_seg, base_liberada, tamanio_liberado);
    return 0;
}

int crear_segmento(int pid, int id_seg, int tamanio) {
    int max_size = config_get_int_value(config, "SEGMENT_MAX_SIZE");

    if(tamanio > max_size){
        log_error(logger,"PID %d intenta crear segmento %d de tamaño %d > SEGMENT_MAX_SIZE (%d)",pid, id_seg, tamanio, max_size);

        return -1; // o el código que ya usen para error
    }

    pthread_mutex_lock(&mutex_procesos);
    pthread_mutex_lock(&mutex_huecos);

    /* 1. Calcular espacio libre total */
    int total_libre = 0;
    for (int i = 0; i < list_size(huecos_libres); i++) {
        t_hueco* h = list_get(huecos_libres, i);
        total_libre += h->tamanio;
    }

    if (total_libre < tamanio) {
        pthread_mutex_unlock(&mutex_huecos);
        pthread_mutex_unlock(&mutex_procesos);
        log_warning(logger, "PID %d seg %d: sin memoria (%d disponible, %d pedido)",
                    pid, id_seg, total_libre, tamanio);
        return -1;
    }

    /* 2. Buscar hueco contiguo */
    t_hueco* hueco = seleccionar_hueco(tamanio);  /* llama a best o worst */

    if (hueco == NULL) {
        pthread_mutex_unlock(&mutex_huecos);
        pthread_mutex_unlock(&mutex_procesos);
        log_warning(logger, "PID %d seg %d: espacio disponible pero no contiguo → compactar",
                    pid, id_seg);
        return -2;
    }

    /* 3. Reservar el espacio dentro del hueco */
    int base_asignada = hueco->base;

    if (hueco->tamanio == tamanio) {
        /* hueco exacto: eliminarlo */
        int idx = -1;
        for (int i = 0; i < list_size(huecos_libres); i++) {
            if (list_get(huecos_libres, i) == hueco) { idx = i; break; }
        }
        list_remove_and_destroy_element(huecos_libres, idx, free);
    } else {
        /* hueco más grande: recortarlo desde adelante */
        hueco->base    += tamanio;
        hueco->tamanio -= tamanio;
    }

    pthread_mutex_unlock(&mutex_huecos);

    /* 4. Registrar el segmento en la tabla del proceso */
    t_segmento* seg  = malloc(sizeof(t_segmento));
    seg->id_segmento = id_seg;
    seg->base        = base_asignada; // donde arranca en la memoria física global
    seg->limite      = tamanio; // tamaño reservado

    
    t_proceso_memoria* p = buscar_proceso(pid);
    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID %d no encontrado al asignar segmento %d", pid, id_seg);
        free(seg);
        return -1;
    }
    list_add(p->contexto.tabla_de_segmentos, seg);
    pthread_mutex_unlock(&mutex_procesos);

    log_info(logger, "## PID: %d - Segmento Creado %d - Tamaño: %d", pid, id_seg, tamanio);
    return 0;
}

void compactar_memoria(void) {
    /*
     * Precondición: todas las CPUs ya fueron desalojadas.
     * Tarea de esta función: actualizar las bases en las tablas
     * de segmentos y reconstruir huecos_libres con un único hueco.
     * El movimiento físico real de datos (leer del stick viejo,
     * escribir en el nuevo) se hace en op_compactar() de
     * memory_operaciones.c porque necesita los sockets.
     */

    pthread_mutex_lock(&mutex_procesos);
    pthread_mutex_lock(&mutex_huecos);

    /* Calcular la memoria total (segmentos + huecos = constante) */
    int memoria_total = 0;
    for (int i = 0; i < list_size(huecos_libres); i++) {
        t_hueco* h = list_get(huecos_libres, i);
        memoria_total += h->tamanio;
    }
    for (int i = 0; i < list_size(procesos); i++) {
        t_proceso_memoria* p = list_get(procesos, i);
        for (int j = 0; j < list_size(p->contexto.tabla_de_segmentos); j++) {
            t_segmento* s = list_get(p->contexto.tabla_de_segmentos, j);
            memoria_total += s->limite;
        }
    }

    /* Reubicar cada segmento en forma contigua desde la dirección 0 */
    int cursor = 0;
    for (int i = 0; i < list_size(procesos); i++) {
        t_proceso_memoria* p = list_get(procesos, i);
        for (int j = 0; j < list_size(p->contexto.tabla_de_segmentos); j++) {
            t_segmento* s = list_get(p->contexto.tabla_de_segmentos, j);
            log_info(logger, "Compactación: PID %d seg %d: %d → %d",
                     p->pid, s->id_segmento, s->base, cursor);
            s->base = cursor;
            cursor += s->limite;
        }
    }

    /* Reemplazar todos los huecos por uno único al final */
    list_destroy_and_destroy_elements(huecos_libres, free);
    huecos_libres = list_create();

    if (cursor < memoria_total) {
        t_hueco* unico   = malloc(sizeof(t_hueco));
        unico->base      = cursor;
        unico->tamanio   = memoria_total - cursor;
        list_add(huecos_libres, unico);
        log_info(logger, "Compactación: hueco final base=%d tamaño=%d",
                 unico->base, unico->tamanio);
    }

    pthread_mutex_unlock(&mutex_huecos);
    pthread_mutex_unlock(&mutex_procesos);
}



/*int traducir_dir_logica(int pid, int dir_logica, int tamanio, int* dir_fisica_out) {
    int tam_max_seg = config_get_int_value(config, "SEGMENT_MAX_SIZE");
    int num_seg     = dir_logica / tam_max_seg;
    int desplaz     = dir_logica % tam_max_seg;

    pthread_mutex_lock(&mutex_procesos);

    t_proceso_memoria* p = buscar_proceso(pid);
    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "traducir_dir_logica: PID %d no encontrado", pid);
        return -1;
    }

    t_segmento* seg = buscar_segmento(p, num_seg);
    if (seg == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_warning(logger, "PID %d - segmento %d no existe → SEG_FAULT", pid, num_seg);
        return -1;
    }

    if (desplaz + tamanio > seg->limite) {
        pthread_mutex_unlock(&mutex_procesos);
        log_warning(logger, "PID %d - desp %d + tam %d > limite %d → SEG_FAULT",
                    pid, desplaz, tamanio, seg->limite);
        return -1;
    }

    *dir_fisica_out = seg->base + desplaz;
    pthread_mutex_unlock(&mutex_procesos);
    return 0;
}*/



void agregar_hueco(int base, int tamanio) {
    t_hueco* hueco = malloc(sizeof(t_hueco));
    hueco->base    = base;
    hueco->tamanio = tamanio;
 
    pthread_mutex_lock(&mutex_huecos);
 
    int n = list_size(huecos_libres);
    if (n > 0) {
        t_hueco* ultimo = list_get(huecos_libres, n - 1);
        if (ultimo->base + ultimo->tamanio == base) {
            ultimo->tamanio += tamanio;
            free(hueco);
            pthread_mutex_unlock(&mutex_huecos);
            return;
        }
    }
 
    list_add(huecos_libres, hueco);
    pthread_mutex_unlock(&mutex_huecos);
}
 
void fusionar_huecos_adyacentes(void) {
    /* PRECONDICIÓN: mutex_huecos tomado por el caller */
    list_sort(huecos_libres, (void*) comparar_huecos_por_base);
 
    int i = 0;
    while (i < list_size(huecos_libres) - 1) {
        t_hueco* actual    = list_get(huecos_libres, i);
        t_hueco* siguiente = list_get(huecos_libres, i + 1);
 
        if (actual->base + actual->tamanio == siguiente->base) {
            actual->tamanio += siguiente->tamanio;
            list_remove_and_destroy_element(huecos_libres, i + 1, free);
        } else {
            i++;
        }
    }
}
 

