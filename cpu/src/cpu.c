#include "cpu.h"
#include "cpu_instrucciones.c"


t_log* logger; 
t_config* config;

int fd_scheduler;
int fd_kernel_memory;
int fd_memory_stick;


int main(int argc, char* argv[]) {
    // Validación argumentos (TP obligatorio)
    if (argc < 3 ) {
        printf("Uso: %s [CONFIG] [ID_CPU]\n", argv[0]);
        return EXIT_FAILURE;
    }
 
    int id_cpu = atoi(argv[2]);

	config = config_create(argv[1]);
	if(config == NULL){
    	printf("Error al cargar config\n");
    	return EXIT_FAILURE;
	}
	
	//Logger
	//logger = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    //Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

    logger = log_create("cpu.log", "CPU", 1, log_level);

	//CONEXIONES
    conectar_a_kernel_memory(id_cpu);
	conectar_a_scheduler(id_cpu);
	conectar_a_memory_stick(id_cpu);

	log_info(logger, "CPU %d lista para recibir procesos", id_cpu);

	while(1) {
        // Esperar el ID del proceso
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
    

        // CLEANUP
        config_destroy(config);
        log_destroy(logger);

        return EXIT_SUCCESS;
}


    void ejecutar_ciclo_instruccion(t_contexto* ctx) {
        bool proceso_terminado = false;

        while (!proceso_terminado) {

            char* instruccion = pedir_instruccion_a_memoria(ctx->pid, ctx->PC);
            log_info(logger, "## PID: %d - FETCH - PC: %d - %s", ctx->pid, ctx->PC, instruccion);


            char** tokens = string_split(instruccion, " ");
            

            if (strcmp(tokens[0], "EXIT") == 0) {
                proceso_terminado = true;
            } else {
                // Llamamos a la función delegada
                ejecutar_instruccion(ctx, tokens);
                ctx->PC++; // Incrementamos PC solo si no fue EXIT
            }


            string_array_destroy(tokens);
            free(instruccion);

            if (check_interrupt()) {
                enviar_contexto_a_memoria(ctx);
                proceso_terminado = true;
            }
        }
    }




}

void conectar_a_scheduler(int id_cpu){

	char* ip = config_get_string_value(config, "IP_SCHEDULER");
	char* puerto = config_get_string_value(config, "PUERTO_SCHEDULER");
	
	fd_scheduler = crear_conexion(ip, puerto);
	if(fd_scheduler == -1){
		log_error(logger, "Error al conectar con Kernel Scheduler");
		exit(EXIT_FAILURE);
	}

	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_scheduler, &mi_identidad, sizeof(t_modulo), 0);//Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    send(fd_scheduler, &id_cpu, sizeof(int), 0);
	log_info(logger, "CPU %d conectada al Kernel Scheduler", id_cpu);

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_scheduler);
        if(cod_op == -1) break; // Se desconectó
    }
	*/
	//close(fd_scheduler);
	
}

void conectar_a_kernel_memory(int id_cpu){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0);//Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    send(fd_kernel_memory, &id_cpu, sizeof(int), 0);
	log_info(logger, "CPU %d conectada al Kernel Memory", id_cpu);

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_kernel_memory);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	//close(fd_kernel_memory);
}

void conectar_a_memory_stick(int id_cpu){
	char *ip = config_get_string_value(config, "IP_MEMORY_STICK");
	char *puerto = config_get_string_value(config, "PUERTO_MEMORY_STICK");

	fd_memory_stick = crear_conexion(ip, puerto);
	if(fd_memory_stick == -1){
		log_error(logger, "Error al conectar con Memory Stick");
		return;
	}
	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU;

    send(fd_memory_stick, &mi_identidad, sizeof(int), 0);
    send(fd_memory_stick, &id_cpu, sizeof(int), 0); // 🔴 consistente

    log_info(logger, "CPU %d conectada a Memory Stick", id_cpu);

	//SE QUEDA ESPERANDO ORDENES
	/*
    while(1) {
        int cod_op = recibir_operacion(fd_memory_stick);
        if(cod_op == -1) break; // Se desconectó
    }*/
	
	//close(fd_memory_stick);
}

/*void enviar_pid_a_memoria(int fd_kernel_memory, int pid) {
    // 1. Definimos el código de operación
    op_code operacion = INIT_PROC;

    // 2. Enviamos el código para que el KM sepa qué hacer
    send(fd_kernel_memory, &operacion, sizeof(op_code), 0);

    // 3. Enviamos el PID propiamente dicho
    send(fd_kernel_memory, &pid, sizeof(int), 0);
    
    log_info(logger, "## CPU solicitando contexto del PID: %d a Memory", pid);
}
*/


