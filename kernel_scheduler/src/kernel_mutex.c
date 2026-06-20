#include "kernel_mutex.h"

t_list* lista_mutex;
pthread_mutex_t mutex_lista_mutex;
extern t_log* logger;

void iniciar_lista_mutexes(void){
    lista_mutex = list_create();
    pthread_mutex_init(&mutex_lista_mutex, NULL);
}

t_mutex* crear_mutex(t_pcb* pcb, char* nombre){
    log_info(logger, "## (%d) - Solicitó syscall: MUTEX_CREATE", pcb->pid);

    t_mutex* nuevo_mutex = malloc(sizeof(t_mutex));
    nuevo_mutex->nombre = string_duplicate(nombre);
    nuevo_mutex->duenio = NULL;
    nuevo_mutex->cola_espera = list_create();
    pthread_mutex_init(&(nuevo_mutex->mutex_interno), NULL);

    pthread_mutex_lock(&mutex_lista_mutex);
    list_add(lista_mutex, nuevo_mutex);
    pthread_mutex_unlock(&mutex_lista_mutex);

    return nuevo_mutex;
}

void ejecutar_wait_mutex(t_pcb* solicitante, t_mutex* mutex) {
    pthread_mutex_lock(&mutex->mutex_interno);

    if (mutex->duenio == NULL) {
        // Caso simple: Mutex libre
        mutex->duenio = solicitante;
        list_add(solicitante->mutex_poseidos, mutex);
    } else {
        // Caso: Mutex ocupado
        
        solicitante->estado = BLOCK;
        list_add(mutex->cola_espera, solicitante);
        propagar_herencia_prioridad(solicitante);

        int nueva_prio_heredada = obtener_prioridad_maxima_bloqueados(mutex);
        t_pcb* duenio_actual = mutex->duenio;

        int prioridad_a_aplicar = (duenio_actual->prioridad_base > nueva_prio_heredada) ? 
                                   duenio_actual->prioridad_base : nueva_prio_heredada;

        if (duenio_actual->prioridad_actual != prioridad_a_aplicar) {
            log_info(logger, "HERENCIA DE PRIORIDAD: PID %d eleva prioridad a %d", 
                     duenio_actual->pid, prioridad_a_aplicar);
            
            duenio_actual->prioridad_actual = prioridad_a_aplicar;

            if (duenio_actual->estado == READY) {
                reordenar_cola_ready();
            }
            verificar_desalojo_por_prioridad(duenio_actual->prioridad_actual);
        }
    }

    pthread_mutex_unlock(&mutex->mutex_interno);
}

void ejecutar_signal_mutex(t_mutex* mutex) {
    pthread_mutex_lock(&mutex->mutex_interno);

    // Restauro prioridad del dueño actual antes de liberarlo
    if (mutex->duenio != NULL) {
        list_remove_element(mutex->duenio->mutex_poseidos, mutex);

        mutex->duenio->prioridad_actual = calcular_prioridad_actual_proceso(mutex->duenio);
        if (mutex->duenio->estado == READY) {
            reordenar_cola_ready(); 
        }
    }

    // Desbloquear al primero de la cola de espera
    if (!list_is_empty(mutex->cola_espera)) {
        t_pcb* siguiente_pcb = list_remove(mutex->cola_espera, 0);
        siguiente_pcb->estado = READY;
        
        pthread_mutex_lock(&mutex_cola_ready);
        list_add(colas_ready[siguiente_pcb->prioridad_actual], siguiente_pcb);
        reordenar_cola_ready();
        pthread_mutex_unlock(&mutex_cola_ready);

        verificar_desalojo_por_prioridad(siguiente_pcb->prioridad_actual);
        sem_post(&sem_procesos_ready);
    }

    pthread_mutex_unlock(&mutex->mutex_interno);
}

void propagar_herencia_prioridad(t_pcb* pcb_bloqueado) {
    t_mutex* mutex_esperado = buscar_mutex(pcb_bloqueado->recurso_esperando);
    
    if (mutex_esperado == NULL || mutex_esperado->duenio == NULL) {
        return;
    }

    t_pcb* duenio_actual = mutex_esperado->duenio;

    if (duenio_actual->prioridad_actual < pcb_bloqueado->prioridad_actual) {
        log_info(logger, "HERENCIA TRANSITIVA: PID %d eleva prioridad a %d por PID %d", 
                 duenio_actual->pid, pcb_bloqueado->prioridad_actual, pcb_bloqueado->pid);
        
        duenio_actual->prioridad_actual = pcb_bloqueado->prioridad_actual;

        if (duenio_actual->estado == READY) {
            reordenar_cola_ready();
        }

        if (duenio_actual->estado == BLOCK) {
            propagar_herencia_prioridad(duenio_actual);
        }
    }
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
        m->duenio = pcb; // registra que ahora lo posee
        list_add(pcb->mutex_poseidos, m); 
        pthread_mutex_unlock(&m->mutex_interno);

        log_info(logger, "## (%d) Toma el Mutex %s", pcb->pid, nombre);
        // No hay transición de estado: la CPU sigue con el mismo proceso
    } else {
        // Mutex tomado: bloquear el proceso
        list_add(m->cola_espera, pcb);
        t_pcb* duenio = m->duenio;
        pthread_mutex_unlock(&m->mutex_interno);

        pcb->estado           = BLOCK;
        pcb->recurso_esperando = string_duplicate(nombre);

        log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);

        /*t_args_suspension* args_susp = malloc(sizeof(t_args_suspension));
        args_susp->pcb = pcb;
        pthread_t hilo_susp;
        pthread_create(&hilo_susp, NULL, timer_suspension, args_susp);
        pthread_detach(hilo_susp); */
        
        aplicar_herencia(duenio);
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

    list_remove_element(pcb->mutex_poseidos, mutex);

    if (!list_is_empty(mutex->cola_espera)) {
        t_pcb* pcb_desbloqueado = list_remove(mutex->cola_espera,0);
        
        mutex->duenio = pcb_desbloqueado; 

        list_add(pcb_desbloqueado->mutex_poseidos, mutex);

        pthread_mutex_unlock(&(mutex->mutex_interno));
    
        if (pcb_desbloqueado->recurso_esperando != NULL) {
            free(pcb_desbloqueado->recurso_esperando);
            pcb_desbloqueado->recurso_esperando = NULL;
        }
        log_info(logger, "## (%d) Toma el Mutex %s", pcb_desbloqueado->pid, nombre);
         
         // restaurar la prioridad del que libera (ya no bloquea a este esperante)
        aplicar_restauracion(pcb);

        // psar el nuevo dueño a ready
        pasar_a_ready(pcb_desbloqueado);
         
    } else {
        mutex->duenio = NULL;
        pthread_mutex_unlock(&(mutex->mutex_interno));

        aplicar_restauracion(pcb);
    }
}

void aplicar_restauracion(t_pcb* pcb) {
    int prio_nueva = calcular_prioridad_actual_proceso(pcb);

    if (prio_nueva != pcb->prioridad_actual) {
        log_info(logger, "## %d Cambio de prioridad: %d - %d",
                 pcb->pid, pcb->prioridad_actual, prio_nueva);

        pcb->prioridad_actual = prio_nueva;

        if (pcb->estado == READY) {
            pthread_mutex_lock(&mutex_cola_ready);
            reordenar_cola_ready();
            pthread_mutex_unlock(&mutex_cola_ready);
        }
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

//FIN DE PROCESO
void liberar_mutex_por_fin_proceso(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_lista_mutex);

    for (int i = 0; i < list_size(lista_mutex); i++) {
        t_mutex* m = list_get(lista_mutex, i);
        pthread_mutex_lock(&m->mutex_interno);

        if (m->duenio == pcb) {
            if (list_is_empty(m->cola_espera)) {
                m->duenio = NULL;
            } else {
                t_pcb* sig = list_remove(m->cola_espera,0);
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
            t_list* nueva = list_create();
            while (!list_is_empty(m->cola_espera)) {
                t_pcb* candidato = list_remove(m->cola_espera,0);
                if (candidato->pid != pcb->pid)
                    list_add(nueva, candidato);
            }
            list_destroy(m->cola_espera);
            m->cola_espera = nueva;
        }

        pthread_mutex_unlock(&m->mutex_interno);
    }

    pthread_mutex_unlock(&mutex_lista_mutex);
}

//BUSQUEDA
int obtener_prioridad_maxima_bloqueados(t_mutex* mutex) {
   int max_prio = -1; // O el valor mínimo de prioridad de tu sistema -- Se necesita que el valor incial sea -1 para que llame la funcion sepa que no hay nadie esperando

    for (int i = 0; i < list_size(mutex->cola_espera); i++) {
        t_pcb* pcb_bloqueado = (t_pcb*) list_get(mutex->cola_espera, i);
        
        if (max_prio == -1 || pcb_bloqueado->prioridad_actual < max_prio) {
            max_prio = pcb_bloqueado->prioridad_actual;
        }
    }
    
    return max_prio; 
}

t_pcb* encontrar_proceso_menor_prioridad_en_exec(int prioridad_candidata) {
    t_pcb* pcb_menor_prio = NULL;

    pthread_mutex_lock(&mutex_cola_exec); 

    for (int i = 0; i < list_size(cola_exec); i++) {
        t_pcb* pcb_actual = (t_pcb*)list_get(cola_exec, i);
        
        if (pcb_actual->prioridad_actual < prioridad_candidata) {
            if (pcb_menor_prio == NULL || pcb_actual->prioridad_actual < pcb_menor_prio->prioridad_actual) {
                pcb_menor_prio = pcb_actual;
            }
        }
    }

    pthread_mutex_unlock(&mutex_cola_exec);
    return pcb_menor_prio;
}

void verificar_desalojo_por_prioridad(int nueva_prioridad) {
    pthread_mutex_lock(&mutex_cola_exec);
    
    for (int i = 0; i < list_size(cola_exec); i++) {
        t_proceso_exec* exec = (t_proceso_exec*)list_get(cola_exec, i);
        
        // Si el proceso en ejecución tiene menor prioridad, lo desalojamos
        if (exec->pcb->prioridad_actual > nueva_prioridad) {
            log_info(logger, "DESALOJO: PID %d desalojado", exec->pcb->pid);
            enviar_interrupcion_cpu(exec->socket_cpu, MOTIVO_DESALOJO_PRIORIDAD);
        }
    }
    
    pthread_mutex_unlock(&mutex_cola_exec);
}

int calcular_prioridad_actual_proceso(t_pcb* pcb) {

    int prio_resultante = pcb->prioridad_base;

    pthread_mutex_lock(&mutex_lista_mutex);

    for (int i = 0; i < list_size(pcb->mutex_poseidos); i++) {
        t_mutex* m = (t_mutex*) list_get(pcb->mutex_poseidos, i);

        pthread_mutex_lock(&m->mutex_interno);
        int prio_esperando = obtener_prioridad_maxima_bloqueados(m);  // -1 si nadie espera
        pthread_mutex_unlock(&m->mutex_interno);

        // si alguien espera este mutex y es mas prioritario heredamos
        if (prio_esperando != -1 && prio_esperando < prio_resultante) {
            prio_resultante = prio_esperando;
        }
    }

    pthread_mutex_unlock(&mutex_lista_mutex);

    return prio_resultante;
}

void aplicar_herencia(t_pcb* duenio) {
    if (duenio == NULL) return;

    int prio_nueva = calcular_prioridad_actual_proceso(duenio);

    if (prio_nueva != duenio->prioridad_actual) {
        log_info(logger, "## %d Cambio de prioridad: %d - %d",
                 duenio->pid, duenio->prioridad_actual, prio_nueva);

        duenio->prioridad_actual = prio_nueva;

        // si el dueño esta en ready, su posición en la cola cambió
        if (duenio->estado == READY) {
            pthread_mutex_lock(&mutex_cola_ready);
            reordenar_cola_ready();
            pthread_mutex_unlock(&mutex_cola_ready);
        }

        // esta es la parte mas loca si el dueño esta esperando otro mutex, hacemos herencia transitiva
        if (duenio->estado == BLOCK && duenio->recurso_esperando != NULL) {
            t_mutex* m_esperado = buscar_mutex(duenio->recurso_esperando);
            if (m_esperado != NULL && m_esperado->duenio != NULL) {
                aplicar_herencia(m_esperado->duenio);   // recursivo
            }
        }
    }
}