#include "cpu_procesos.h"

void procesar() {

	while(1) {
        // esperamos el id del proceso

        int cod_op = recibir_operacion(fd_scheduler_procesos);
        if(cod_op == -1) {
            log_error(logger, "Se desconectó el Scheduler");
            break;
        }

        int pid;

        if(recv(fd_scheduler_procesos, &pid, sizeof(int), MSG_WAITALL) <= 0){
            log_error(logger, "Se desconectó el Kernel Scheduler");
            break;
        }
        log_info(logger, "## RECIBÍ PID: %d. Le pido contexto a Memoria.", pid);
        // le pedimos el contexto al kernel memory si recibe el pid



        pedir_sticks_a_memoria();
        
        t_contexto ctx = pedir_contexto_a_memoria(pid);
        //El Kernel Memory les devuelve los registros (AX en 0, BX en 0) Y LA TABLA DE SEGMENTOS
        //(el mapa de dónde tiene permisos para acceder ese proceso).

        if (ctx.pid == -1) {
            log_error(logger, "No se pudo pedir el contexto de memoria. Aborto este PID %d.", pid);

            t_paquete *paquete = crear_paquete(DESALOJO_PROCESO);
            agregar_a_paquete(paquete, &pid, sizeof(int));
            t_motivo_desalojo motivo = MOTIVO_ERROR_COMUNICACIONES;
            agregar_a_paquete(paquete, &motivo, sizeof(t_motivo_desalojo));
            enviar_paquete(paquete, fd_scheduler_procesos);
            eliminar_paquete(paquete);

        } else {
            // Esta función va a seguir corriendo hasta que llegue una interrupción
            log_info(logger, "## PID: %d - Proceso recibido, PC: %d", ctx.pid, ctx.PC);

        
            // Aquí adentro ocurre el FETCH-DECODE-EXECUTE
            ejecutar_ciclo_instruccion(&ctx);
            // guardamos el contexto actualizado antes de liberar la CPU, cuando termina guardamos los cambios
            //int cod_guardar = GUARDAR_CONTEXTO;
            //send(fd_kernel_memory, &cod_guardar, sizeof(int), 0);
            //send(fd_kernel_memory, &ctx, sizeof(t_contexto), 0);
            if (ctx.tabla_de_segmentos != NULL) {
                list_destroy_and_destroy_elements(ctx.tabla_de_segmentos, free);
            }
            
            log_info(logger, "## CPU libre. Esperando próximo proceso.");
    
        }
    }
    

}





