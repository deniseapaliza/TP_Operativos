#include "kernel_mutex.h"

t_list* lista_mutex;
pthread_mutex_t mutex_lista_mutex;
extern t_log* logger;

void iniciar_lista_mutexes(void){
    lista_mutex = list_create();
    pthread_mutex_init(&mutex_lista_mutexes, NULL);
}

t_mutex* crear_mutex(t_pcb* pcb, char* nombre){
    log_info(logger, "## (%d) - Solicitó syscall: MUTEX_CREATE", pcb->pid);

    t_mutex* nuevo_mutex = malloc(sizeof(t_mutex));
    nuevo_mutex->nombre = string_duplicate(nombre);
    nuevo_mutex->duenio = NULL;
    nuevo_mutex->cola_espera = queue_create();
    pthread_mutex_init(&(nuevo_mutex->mutex_interno), NULL);

    pthread_mutex_lock(&mutex_lista_mutex);
    list_add(lista_mutex, nuevo_mutex);
    pthread_mutex_unlock(&mutex_lista_mutex);

    return nuevo_mutex;
}

//LOCK
void mutex_lock(t_pcb* pcb, char* nombre, int socket_cpu){
    log_info(logger, "## (%d) - Solicitó syscall: MUTEX_LOCK", pcb->pid);

    t_mutex* m = buscar_mutex(nombre);
    if (m == NULL) {
        log_error(logger, "## (%d) MUTEX_LOCK: mutex '%s' no existe", pcb->pid, nombre);
        return;
    }

    pthread_mutex_lock(&m->mutex_interno);

    if (m->duenio == NULL) {
        // Mutex libre: el proceso lo toma y sigue ejecutando
        m->duenio = pcb;
        pthread_mutex_unlock(&m->mutex_interno);

        log_info(logger, "## (%d) Toma el Mutex %s", pcb->pid, nombre);
        // No hay transición de estado: la CPU sigue con el mismo proceso
    } else {
        // Mutex tomado: bloquear el proceso
        queue_push(m->cola_espera, pcb);
        pthread_mutex_unlock(&m->mutex_interno);

        pcb->estado           = BLOCK;
        pcb->recurso_esperando = string_duplicate(nombre);

        log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);

        // Liberar la CPU para que atienda otro proceso
        marcar_cpu_libre(socket_cpu);
        // sin este post el planificador queda dormido en sem_wait(&sem_procesos_ready)
        // aunque haya procesos en READY listos para ejecutar
        sem_post(&sem_procesos_ready);
    }
}


void mutex_unlock(t_pcb* pcb, char* nombre, int socket_cpu){
    log_info(logger, "## (%d) - Solicitó syscall: MUTEX_UNLOCK", pcb->pid);

    t_mutex* mutex = buscar_mutex(nombre);
    
    if(mutex == NULL) {
        pasar_a_exit(pcb);
        sem_post(&sem_cpu_libre);
        return;
    }

    if (mutex->duenio != pcb) {
        log_error(logger, "## (%d) intentó liberar mutex '%s' que no le pertenece", pcb->pid, nombre);
        return;
    }

    log_info(logger, "## (%d) Libera el Mutex %s", pcb->pid, nombre);

    pthread_mutex_lock(&(mutex->mutex_interno));
    if (!queue_is_empty(mutex->cola_espera)) {
        t_pcb* pcb_desbloqueado = queue_pop(mutex->cola_espera);
        
        mutex->duenio = pcb_desbloqueado; 

        pthread_mutex_unlock(&(mutex->mutex_interno));
    
        if (pcb_desbloqueado->recurso_esperando != NULL) {
            free(pcb_desbloqueado->recurso_esperando);
            pcb_desbloqueado->recurso_esperando = NULL;
        }
        log_info(logger, "## (%d) Toma el Mutex %s", pcb_desbloqueado->pid, nombre);
        log_info(logger, "## (%d) Pasa del estado BLOCK al estado READY", pcb_desbloqueado->pid);
        
        
        pasar_a_ready(pcb_desbloqueado); 
    } else {
        mutex->duenio = NULL;
        pthread_mutex_unlock(&(mutex->mutex_interno));
    }
}

t_mutex* buscar_mutex(char* nombre){
    t_mutex* encontrado = NULL; // Inicializamos en NULL por defecto
    
    pthread_mutex_lock(&mutex_lista_mutex);
    
    // Iteramos manualmente la lista
    int elementos_totales = list_size(lista_mutex);
    for (int i = 0; i < elementos_totales; i++) {
        t_mutex* mutex_actual = (t_mutex*) list_get(lista_mutex, i);
        
        // Comparamos
        if (string_equals_ignore_case(mutex_actual->nombre, nombre)) {
            encontrado = mutex_actual;
            break; // Lo encontramos, cortamos el loop
        }
    }
    
    pthread_mutex_unlock(&mutex_lista_mutex);
    
    return encontrado;
}

//fIN DE PROCESO
void liberar_mutex_por_fin_proceso(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_lista_mutex);

    for (int i = 0; i < list_size(lista_mutex); i++) {
        t_mutex* m = list_get(lista_mutex, i);
        pthread_mutex_lock(&m->mutex_interno);

        if (m->duenio == pcb) {
            if (queue_is_empty(m->cola_espera)) {
                m->duenio = NULL;
            } else {
                t_pcb* sig = queue_pop(m->cola_espera);
                m->duenio = sig;

                // FIX: faltaba limpiar recurso_esperando igual que en mutex_unlock
                if (sig->recurso_esperando != NULL) {
                    free(sig->recurso_esperando);
                    sig->recurso_esperando = NULL;
                }

                log_info(logger,
                    "## (%d) Pasa del estado BLOCK al estado READY "
                    "(mutex liberado por fin de proceso %d)",
                    sig->pid, pcb->pid);

                // FIX: se libera mutex_interno ANTES de llamar a pasar_a_ready
                // pasar_a_ready toca mutex_cola_ready → si no liberamos antes podría haber deadlock
                pthread_mutex_unlock(&m->mutex_interno);
                pasar_a_ready(sig);
                continue; // FIX: el continue evita el unlock duplicado al final del loop
            }
        } else {
            // reconstrucción de cola sin el proceso muerto (sin cambios, estaba bien)
            t_queue* nueva = queue_create();
            while (!queue_is_empty(m->cola_espera)) {
                t_pcb* candidato = queue_pop(m->cola_espera);
                if (candidato->pid != pcb->pid)
                    queue_push(nueva, candidato);
            }
            queue_destroy(m->cola_espera);
            m->cola_espera = nueva;
        }

        pthread_mutex_unlock(&m->mutex_interno);
    }

    pthread_mutex_unlock(&mutex_lista_mutex);
}