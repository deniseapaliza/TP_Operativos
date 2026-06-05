#include "kernel_peticiones.h"

void atender_peticiones(int socket, int modulo, t_io_interfaz *io_conectada){

    while (1){
        op_code cod_op = recibir_operacion(socket);

        if (cod_op == -1){
            log_warning(logger, "El cliente %d se desconectó.", modulo);
            break;
        }
        switch (cod_op){
        case INIT_PROC:{
            int pid_padre = recibir_entero(socket);
            char *path = recibir_string(socket);
            uint32_t prioridad = (uint32_t)recibir_entero(socket);

            log_info(logger, "## (%d) - Solicitó syscall: INIT_PROC", pid_padre);

            iniciar_nuevo_proceso(path, prioridad);

            free(path);
            break;
        }

        case DESALOJO_PROCESO: {
            t_list *datos = recibir_paquete(socket);

            if (datos == NULL || list_size(datos) < 2) {
                log_error(logger, "DESALOJO_PROCESO: paquete incompleto");
                break;
            }


            /*disclaimer: cuando pasen el op_code desalojo proceso porque quieren entrar en este case, fijense de madnar en el orden correcto.
            primero el pid. y como ultimo elemento el motivo. si el contexto se necesita, enviarlo en el medio.*/
            int pid = *(int *)list_get(datos, 0);

            int indice = 1;
            bool hay_contexto = false;
        
            t_contexto ctx;
            ctx.pid = pid;

            if (list_size(datos) > 2) { //mayor a dos significa que el paquete vino con el contexto tambien
                rellenar_contexto_desde_paquete(&ctx, datos, &indice);
                hay_contexto = true;
            }

            t_motivo_desalojo motivo = *(t_motivo_desalojo *)list_get(datos, indice);
            log_info(logger, "El motivo de desalojo recibido del PID %d es: %d ", pid, motivo);

            t_pcb *pcb = buscar_pcb_por_pid(pid);
            if (pcb == NULL) {
                log_error(logger, "PCB no encontrado para el PID %d. Se ignora el desalojo.", pid);
                if (hay_contexto) {
                    list_destroy_and_destroy_elements(ctx.tabla_de_segmentos, free);
                }
                    list_destroy(datos);
                    break;
            }
            if (hay_contexto) {
                actualizar_contexto_en_pcb(pcb, &ctx);
            }

            switch (motivo){
                case MOTIVO_EXIT_SUCCESS:
                    planificador_finalizar_proceso(pcb, socket, MOTIVO_EXIT);
                    break;

                case MOTIVO_SEGMENTATION_FAULT:
                    planificador_finalizar_proceso(pcb, socket, MOTIVO_SEG_FAULT);
                    break;

                case MOTIVO_FIN_DE_QUANTUM:
                case MOTIVO_DESALOJO_PRIORIDAD:
                    planificador_desalojar_proceso(pcb, socket);
                    break;

                case MOTIVO_DESALOJO_COMPACTACION:
                    planificador_desalojar_por_compactacion(pcb, socket);
                    break;

                case MOTIVO_ERROR_COMUNICACIONES:
                    log_error(logger, "PID %d  fue desalojo por un error.", pid);
                    planificador_finalizar_proceso(pcb, socket, MOTIVO_ERROR_COMUNICACIONES_CON_MEMORIA);
                    break;
                default:
                    log_error(logger, "Motivo de desalojo no reconocido: %d", motivo);
                    break;
                }
                
                if (hay_contexto) {
                    list_destroy_and_destroy_elements(ctx.tabla_de_segmentos, free);
                }
                list_destroy(datos);


            break;
            }

            
        case PAUSAR_POR_SYSCALL:{
            t_list *datos = recibir_paquete(socket);

            int pid = *(int *)list_get(datos, 0);
            char *nombre_ins = (char *)list_get(datos, 1);

            log_info(logger, "## (%d) - Solicitó syscall: %s", pid, nombre_ins);

            t_pcb *pcb = buscar_pcb_por_pid(pid);

            if (strcmp(nombre_ins, "INIT_PROC") == 0){
                char *path = (char *)list_get(datos, 2);
                int prioridad = atoi((char *)list_get(datos, 3));
                iniciar_nuevo_proceso(path, prioridad);
                enviar_contexto_a_cpu(pcb, socket); // padre sigue ejecutando
            }
            else if (strcmp(nombre_ins, "MEM_ALLOC") == 0){
                int id_seg = atoi((char *)list_get(datos, 2));
                int tamanio = atoi((char *)list_get(datos, 3)); // llegan como strings asi los manda la CPU
                log_info(logger, "## (%d) - Solicitó syscall: MEM_ALLOC", pid);
                handle_mem_alloc(pcb, id_seg, tamanio, socket);
            }
            else if (strcmp(nombre_ins, "MEM_FREE") == 0){
                int id_seg = atoi((char *)list_get(datos, 2));
                log_info(logger, "## (%d) - Solicitó syscall: MEM_FREE", pid);
                handle_mem_free(pcb, id_seg, socket);
            }

            list_destroy_and_destroy_elements(datos, free);
            break;
        }

        case DESALOJO_PRIORIDAD:{
            t_contexto *ctx = recibir_contexto(socket);
            t_pcb *pcb = buscar_pcb_por_pid(ctx->pid);
            
            if (pcb != NULL) {
                actualizar_contexto_en_pcb(pcb, ctx);
                planificador_desalojar_proceso(pcb, socket); 
            } else {
                log_error(logger, "PCB no encontrado para PID %d en DESALOJO_PRIORIDAD", ctx->pid);
            }
            
            destruir_contexto(ctx); 
            break;
        }

        case OP_IO_SLEEP:
            handle_io_sleep(socket);
            break;
        case OP_IO_STDIN:
            handle_io_stdin(socket);
            break;
        case OP_IO_STDOUT:
            handle_io_stdout(socket);
            break;
        case FIN_IO:
            handle_io_fin(socket, io_conectada);
            break;
        case OP_MUTEX_CREATE:{
            t_list *datos = recibir_paquete(socket); // socket_cliente

            int indice = 0;
            t_contexto ctx;
            ctx.pid = *(int *)list_get(datos, indice++);

            rellenar_contexto_desde_paquete(&ctx, datos, &indice);


            char *nombre_mutex = (char *)list_get(datos, indice);

            t_pcb *pcb = buscar_pcb_por_pid(ctx.pid);
            if(pcb != NULL) {
                actualizar_contexto_en_pcb(pcb, &ctx);
                crear_mutex(pcb, nombre_mutex);
                enviar_contexto_a_cpu(pcb, socket);
            }

            list_destroy_and_destroy_elements(ctx.tabla_de_segmentos, free);
            list_destroy_and_destroy_elements(datos, free);
            break;
        }
        case OP_MUTEX_LOCK:{
            t_list *datos = recibir_paquete(socket);

            int indice = 0;
            t_contexto ctx;
            ctx.pid = *(int *)list_get(datos, indice++);
            rellenar_contexto_desde_paquete(&ctx, datos, &indice);

            char *nombre_mutex = (char *)list_get(datos, indice);

            t_pcb *pcb = buscar_pcb_por_pid(ctx.pid);
            if(pcb != NULL) {
                actualizar_contexto_en_pcb(pcb, &ctx);
                mutex_lock(pcb, nombre_mutex, socket);

                if (pcb->estado == EXEC){
                    enviar_contexto_a_cpu(pcb, socket);
                }
            }
            list_destroy_and_destroy_elements(ctx.tabla_de_segmentos, free);
            list_destroy_and_destroy_elements(datos, free);
            break;
        }
        case OP_MUTEX_UNLOCK:{
            t_list *datos = recibir_paquete(socket);

            int indice = 0;
            t_contexto ctx;
            ctx.pid = *(int *)list_get(datos, indice++);
            rellenar_contexto_desde_paquete(&ctx, datos, &indice);

            char *nombre_mutex = (char *)list_get(datos, indice);

            t_pcb *pcb = buscar_pcb_por_pid(ctx.pid);
            if(pcb != NULL) {
                actualizar_contexto_en_pcb(pcb, &ctx);
                mutex_unlock(pcb, nombre_mutex, socket);
                enviar_contexto_a_cpu(pcb, socket);
            }
            
            list_destroy_and_destroy_elements(ctx.tabla_de_segmentos, free);
            list_destroy_and_destroy_elements(datos, free);
            break;
        }
        case MENSAJE:{
            recibir_mensaje(socket);
            break;
        }
        case PAQUETE:{
            t_list *lista = recibir_paquete(socket);
            log_info(logger, "Me llegaron valores en paquete.");

            void iterator(char *value){
                log_info(logger, "%s", value);
            }
            list_iterate(lista, (void *)iterator);
            list_destroy_and_destroy_elements(lista, free);
            break;
        }
        
        default:{
            log_warning(logger, "Operacion desconocida.");
            break;
        }
        }
    }
    close(socket);
}

void enviar_interrupcion(int fd_interrupt, t_motivo_desalojo motivo) {
    t_paquete* paquete = crear_paquete(OP_INTERRUPCION);
    agregar_a_paquete(paquete, &motivo, sizeof(t_motivo_desalojo));
    enviar_paquete(paquete, fd_interrupt);
    eliminar_paquete(paquete);
    
    log_info(logger, "Interrupción enviada a CPU: Motivo %d", motivo);
}


void rellenar_contexto_desde_paquete(t_contexto* ctx, t_list* datos, int* indice) {
    ctx->PC = *(uint32_t *)list_get(datos, (*indice)++);
    ctx->registros = *(t_registros *)list_get(datos, (*indice)++);
    
    int cant_seg = *(int *)list_get(datos, (*indice)++);
    ctx->tabla_de_segmentos = list_create();
    for (int i = 0; i < cant_seg; ++i) {
        t_segmento *seg = malloc(sizeof(t_segmento));
        *seg = *(t_segmento *)list_get(datos, (*indice)++);
        list_add(ctx->tabla_de_segmentos, seg);
    }
}

