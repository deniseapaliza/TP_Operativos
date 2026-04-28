#include "cpu_procesos.h"

void procesar(t_log* logger) {

	while(1) {
        // esperamos el id del proceso
        int pid;

        if(recv(fd_scheduler, &pid, sizeof(int), MSG_WAITALL) <= 0){
            log_error(logger, "Se desconectó el Kernel Scheduler");
            break;
        }
        
        // le pedimos el contexto al kernel memory si recibe el pid
        int cod_pedir = PEDIR_CONTEXTO; 
        send(fd_kernel_memory, &cod_pedir, sizeof(int), 0);
        send(fd_kernel_memory, &pid, sizeof(int), 0);

        // recibimos el contexto
        t_contexto ctx;
        recv(fd_kernel_memory, &ctx, sizeof(t_contexto), MSG_WAITALL);
        log_info(logger, "## PID: %d - Contexto recibido. PC inicial: %d", pid, ctx.PC);

        // Aquí adentro ocurre el FETCH-DECODE-EXECUTE
        // Esta función va a seguir corriendo hasta que llegue una interrupción
        ejecutar_ciclo_instruccion(&ctx);
        log_info(logger, "## PID: %d - Proceso recibido, PC: %d", ctx.pid, ctx.PC);

        // guardamos el contexto actualizado antes de liberar la CPU, cuando termina guardamos los cambios
        int cod_guardar = GUARDAR_CONTEXTO;
        send(fd_kernel_memory, &cod_guardar, sizeof(int), 0);
        send(fd_kernel_memory, &ctx, sizeof(t_contexto), 0);


        log_info(logger, "## CPU libre. Esperando próximo proceso.");
 
    }
    

}





