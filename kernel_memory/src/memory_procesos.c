#include "memory_procesos.h"

t_list* huecos_libres;
static bool comparar_huecos_por_base(void* a, void* b);
static void fusionar_huecos_adyacentes(void);

t_proceso_memoria* buscar_proceso(int pid) {
    for(int i = 0; i < list_size(procesos); i++) {
        t_proceso_memoria* p = list_get(procesos, i);
        if(p->pid == pid) return p;
    }
    return NULL;
}

void iniciar_proceso(int pid, char* path_relativo) {

    char* base = config_get_string_value(config, "SCRIPTS_BASEPATH");
    char* full_path = string_from_format("%s/%s", base, path_relativo);
    //char* full_path = strdup(path_relativo);
    
    FILE* f = fopen(full_path, "r");

    if (!f) {
        log_error(logger, "No se pudo abrir el archivo: %s", full_path);
        free(full_path);
        return;
    }

    t_proceso_memoria* p = malloc(sizeof(t_proceso_memoria));
    p->pid = pid;
    p->instrucciones = NULL;
    p->cantidad_instrucciones = 0;

    memset(&(p->contexto), 0, sizeof(t_contexto));
    p->contexto.pid = pid;

    char* line = NULL;
    size_t len = 0;

    while (getline(&line, &len, f) != -1) {
        // Sacar el \n que deja getline
        char* nl = strchr(line, '\n');
        if (nl) *nl = '\0';

        // Ignorar líneas vacías
        if (strlen(line) == 0) continue;
        
        p->instrucciones = realloc(p->instrucciones, sizeof(char*) * (p->cantidad_instrucciones + 1));
        p->instrucciones[p->cantidad_instrucciones] = strdup(line);
        p->cantidad_instrucciones++;
    }
    log_info(logger, "Cantidad de instrucciones: %d ", p->cantidad_instrucciones);

    fclose(f);
    free(full_path);
    if(line) free(line);
    
    p->tabla_segmentos = list_create(); 

    pthread_mutex_lock(&mutex_procesos);
    list_add(procesos, p);
    pthread_mutex_unlock(&mutex_procesos);

    log_info(logger, "## PID: %d - Proceso Creado", pid);
}

void finalizar_proceso(int pid) {
    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);
    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID %d no encontrado al finalizar", pid);
        return;
    }

    // Devolver todos los segmentos como huecos libres
    pthread_mutex_lock(&mutex_huecos);
    for (int i = 0; i < list_size(p->tabla_segmentos); i++) {
        t_segmento* seg = list_get(p->tabla_segmentos, i);
        t_hueco* h = malloc(sizeof(t_hueco));
        h->base    = seg->base;
        h->tamanio = seg->limite;
        list_add(huecos_libres, h);
    }
    fusionar_huecos_adyacentes();
    pthread_mutex_unlock(&mutex_huecos);

    // Liberar instrucciones
    for (int i = 0; i < p->cantidad_instrucciones; i++)
        free(p->instrucciones[i]);
    free(p->instrucciones);

    // Liberar tabla de segmentos y el proceso
    list_destroy_and_destroy_elements(p->tabla_segmentos, free);

    int idx = -1;
    for (int i = 0; i < list_size(procesos); i++) {
        if (((t_proceso_memoria*)list_get(procesos, i))->pid == pid) { idx = i; break; }
    }
    if (idx != -1)
        list_remove_and_destroy_element(procesos, idx, free);

    pthread_mutex_unlock(&mutex_procesos);

    log_info(logger, "## PID: %d - Proceso Finalizado", pid);
}

char* obtener_instruccion(int pid, int pc) {
    pthread_mutex_lock(&mutex_procesos);
 
    t_proceso_memoria* p = buscar_proceso(pid);
    if (!p || pc >= p->cantidad_instrucciones) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID %d o PC %d inválido", pid, pc);
        return strdup("EXIT");
    }
 
    char* instr = strdup(p->instrucciones[pc]);
    pthread_mutex_unlock(&mutex_procesos);
    return instr;
}



//Check 3
/*Recorre la tabla de segmentos de un proceso buscando por id.
 El caller debe tener mutex_procesos tomado.*/
t_segmento* buscar_segmento(t_proceso_memoria* p, int id_seg) {
    for (int i = 0; i < list_size(p->tabla_segmentos); i++) {
        t_segmento* s = list_get(p->tabla_segmentos, i);
        if (s->id_segmento == id_seg) 
            return s;
    }
    return NULL;
}
/*
 * Llamado desde manejar_memory_stick() cuando se conecta un stick.
 * 'base' es la dirección física global donde empieza el stick nuevo
 * (= suma de tamaños de todos los sticks anteriores).
*/
void agregar_hueco(int base, int tamanio) {
    t_hueco* hueco = malloc(sizeof(t_hueco));
    hueco->base = base;
    hueco->tamanio = tamanio;
 
    pthread_mutex_lock(&mutex_huecos);
    
    /* Intentar fusionar con el último hueco si es adyacente */
    int n = list_size(huecos_libres);
    if (n > 0) {
        t_hueco* ultimo = list_get(huecos_libres, n - 1);
        if (ultimo->base + ultimo->tamanio == base) {
            /* son contiguos: ampliar el último en lugar de agregar uno nuevo */
            ultimo->tamanio += tamanio;
            free(hueco);
            pthread_mutex_unlock(&mutex_huecos);
            return;
        }
    }
 
    list_add(huecos_libres, hueco);
    pthread_mutex_unlock(&mutex_huecos);
}

/*
Recorre huecos_libres y devuelve el más chico que entre el segmento.
 NO modifica la lista; el caller es responsable de recortarlo.
*/
t_hueco* buscar_best_fit(int tamanio) {
    t_hueco* elegido = NULL;
 
    for (int i = 0; i < list_size(huecos_libres); i++) {
        t_hueco* h = list_get(huecos_libres, i);
        if (h->tamanio < tamanio) 
            continue; // no entra
        if (elegido == NULL || h->tamanio < elegido->tamanio)
            elegido = h;
    }
    return elegido;
}

// * Devuelve el hueco más grande (el que deja más espacio sobrante).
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

//Lee ALLOCATION_STRATEGY del config y delega a best o worst.
t_hueco* seleccionar_hueco(int tamanio) {
    char* estrategia = config_get_string_value(config, "ALLOCATION_STRATEGY");
    if (strcmp(estrategia, "BEST") == 0)
        return buscar_best_fit(tamanio);
    else
        return buscar_worst_fit(tamanio);
}
    /* * Retorna:
 *   0  → OK, segmento creado
 *  -1  → no hay espacio total suficiente
 *  -2  → hay espacio total pero no contiguo → necesita compactación*/

int crear_segmento(int pid, int id_seg, int tamanio) {

    pthread_mutex_lock(&mutex_huecos);

    /* 1. Calcular espacio libre total */
    int total_libre = 0;
    for (int i = 0; i < list_size(huecos_libres); i++) {
        t_hueco* h = list_get(huecos_libres, i);
        total_libre += h->tamanio;
    }

    if (total_libre < tamanio) {
        pthread_mutex_unlock(&mutex_huecos);
        log_warning(logger, "PID %d seg %d: sin memoria (%d disponible, %d pedido)",
                    pid, id_seg, total_libre, tamanio);
        return -1;
    }

    /* 2. Buscar hueco contiguo */
    t_hueco* hueco = seleccionar_hueco(tamanio);  /* llama a best o worst */

    if (hueco == NULL) {
        pthread_mutex_unlock(&mutex_huecos);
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

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* p = buscar_proceso(pid);
    if (p == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID %d no encontrado al asignar segmento %d", pid, id_seg);
        free(seg);
        return -1;
    }
    list_add(p->tabla_segmentos, seg);
    pthread_mutex_unlock(&mutex_procesos);

    log_info(logger, "## PID: %d - Segmento Creado %d - Tamaño: %d",
             pid, id_seg, tamanio);
    return 0;
}

/* Comparador para list_sort — ordena huecos de menor a mayor base */
static bool comparar_huecos_por_base(void* a, void* b) {
    return ((t_hueco*)a)->base < ((t_hueco*)b)->base;
}
 /*
 * Recorre huecos_libres (ya ordenados por base) y une los que sean
 * contiguos en memoria.  Debe llamarse con mutex_huecos tomado.
*/
//static void fusionar_huecos_adyacentes(void)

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
    for (int i = 0; i < list_size(p->tabla_segmentos); i++) {
        t_segmento* s = list_get(p->tabla_segmentos, i);
        if (s->id_segmento == id_seg) { seg = s; idx = i; break; }
    }
    if (seg == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID %d: segmento %d no existe", pid, id_seg);
        return -1;
    }

    int base_liberada    = seg->base;
    int tamanio_liberado = seg->limite;

    list_remove_and_destroy_element(p->tabla_segmentos, idx, free);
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

// Cuando liberás un segmento, el espacio vuelve a la lista de huecos. Si no fusionás, podés tener esto:
//[hueco 50 bytes] [hueco 50 bytes]   → 100 bytes libres pero ningún segmento de 100 entra

void fusionar_huecos_adyacentes(void) {

    /* 1. Ordenar por base para que la fusión sea simple */
    list_sort(huecos_libres, (void*) comparar_huecos_por_base);

    /* 2. Recorrer y fusionar */
    int i = 0;
    while (i < list_size(huecos_libres) - 1) {
        t_hueco* actual    = list_get(huecos_libres, i);
        t_hueco* siguiente = list_get(huecos_libres, i + 1);

        if (actual->base + actual->tamanio == siguiente->base) {
            /* son contiguos: absorber el siguiente en el actual */
            actual->tamanio += siguiente->tamanio;
            list_remove_and_destroy_element(huecos_libres, i + 1, free);
            /* no avanzamos i: hay que revisar el nuevo siguiente */
        } else {
            i++;
        }
    }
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
        for (int j = 0; j < list_size(p->tabla_segmentos); j++) {
            t_segmento* s = list_get(p->tabla_segmentos, j);
            memoria_total += s->limite;
        }
    }

    /* Reubicar cada segmento en forma contigua desde la dirección 0 */
    int cursor = 0;
    for (int i = 0; i < list_size(procesos); i++) {
        t_proceso_memoria* p = list_get(procesos, i);
        for (int j = 0; j < list_size(p->tabla_segmentos); j++) {
            t_segmento* s = list_get(p->tabla_segmentos, j);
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

int traducir_dir_logica(int pid, int dir_logica, int tamanio, int* dir_fisica_out) {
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
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/*
 * Lee `tamanio` bytes a partir de `dir_fisica` (puede abarcar varios sticks).
 * Devuelve un buffer con los datos; el caller lo libera.
 */
void* leer_fisico(uint32_t dir_fisica, int tamanio) {
    void*    buffer   = malloc(tamanio);
    int      leido    = 0;
    uint32_t dir_act  = dir_fisica;

    while (leido < tamanio) {
        int offset_local;
        t_info_stick* stick = obtener_stick_para_dir(dir_act, &offset_local);
        if (!stick) break;

        int disponible = stick->tamanio - offset_local;
        int leer_ahora = MIN(tamanio - leido, disponible);

        void* chunk = leer_de_stick(stick, offset_local, leer_ahora);
        if (chunk) {
            memcpy((char*)buffer + leido, chunk, leer_ahora);
            free(chunk);
        }

        leido   += leer_ahora;
        dir_act += leer_ahora;
    }

    return buffer;
}

/*
 * Escribe `tamanio` bytes de `datos` a partir de `dir_fisica` (puede abarcar varios sticks).
 */
void escribir_fisico(uint32_t dir_fisica, void* datos, int tamanio) {
    int      escrito = 0;
    uint32_t dir_act = dir_fisica;

    while (escrito < tamanio) {
        int offset_local;
        t_info_stick* stick = obtener_stick_para_dir(dir_act, &offset_local);
        if (!stick) break;

        int disponible   = stick->tamanio - offset_local;
        int escribir_ahora = MIN(tamanio - escrito, disponible);

        escribir_en_stick(stick, offset_local, (char*)datos + escrito, escribir_ahora);

        escrito += escribir_ahora;
        dir_act += escribir_ahora;
    }
}

