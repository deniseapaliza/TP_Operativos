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

    pthread_mutex_lock(&mutex_procesos);
    list_add(procesos, p);
    pthread_mutex_unlock(&mutex_procesos);

    log_info(logger, "## PID: %d - Proceso Creado", pid);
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






