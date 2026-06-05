#include "memory_procesos.h"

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
    
    p->contexto.tabla_de_segmentos = list_create(); 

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
    for (int i = 0; i < list_size(p->contexto.tabla_de_segmentos); i++) {
        t_segmento* seg = list_get(p->contexto.tabla_de_segmentos, i);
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
    list_destroy_and_destroy_elements(p->contexto.tabla_de_segmentos, free);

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
        return NULL;
    }
 
    char* instr = strdup(p->instrucciones[pc]);
    pthread_mutex_unlock(&mutex_procesos);
    return instr;
}
