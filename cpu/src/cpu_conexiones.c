#include "cpu_conexiones.h"

extern t_log* logger; // <--- Esto le dice: "Buscá el logger que está en cpu.c"
extern int fd_scheduler;    // Hacé lo mismo con los fds si no los tenés
extern int fd_kernel_memory;
extern int fd_memory_stick;


void conectar_a_scheduler(int id_cpu, t_config* config){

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

void conectar_a_kernel_memory(int id_cpu, t_config* config){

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

void conectar_a_memory_stick(int id_cpu, t_config* config){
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


void finalizar_ejecucion_en_cpu(t_contexto* ctx, t_motivo_desalojo motivo) {
    t_paquete* paquete = crear_paquete(DEVOLUCION_EXIT);
    agregar_a_paquete(paquete, ctx, sizeof(t_contexto));
    agregar_a_paquete(paquete, &motivo, sizeof(int));
    enviar_paquete(paquete, fd_scheduler);
    eliminar_paquete(paquete);
}

/*
void finalizar_ejecucion_en_cpu(int pid, t_motivo_desalojo motivo) {
    t_paquete* paquete = crear_paquete(DESALOJO_PROCESO);

    // Mandamos PID y Motivo
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &motivo, sizeof(t_motivo_desalojo));

    enviar_paquete(paquete, fd_scheduler); //fd_kernel_memory
    eliminar_paquete(paquete);
}
*/


void solicitar_syscall_al_kernel(int pid, char** tokens) {
    t_paquete* paquete = crear_paquete(PAUSAR_POR_SYSCALL);

    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, tokens[0], strlen(tokens[0]) + 1);

    //primer parametro
    if (tokens[1] != NULL) {
        agregar_a_paquete(paquete, tokens[1], strlen(tokens[1]) + 1);
    }
    
    //segundo parametro si lo hay
    if (tokens[2] != NULL) {
        agregar_a_paquete(paquete, tokens[2], strlen(tokens[2]) + 1);
    }

    enviar_paquete(paquete, fd_scheduler);
    eliminar_paquete(paquete);
}


//revisar
void enviar_contexto_a_memoria(t_contexto* ctx) {
	t_paquete* paquete = crear_paquete(GUARDAR_CONTEXTO);

	agregar_a_paquete(paquete, ctx, sizeof(t_contexto));

	enviar_paquete(paquete, fd_kernel_memory);

	eliminar_paquete(paquete);
    
	log_debug(logger, "## PID: %d - Contexto actualizado en Memoria", ctx->pid);
}




/*
op_code operacion = FETCH_INSTRUCCION;
send(fd_kernel_memory, &operacion, sizeof(op_code), 0); // <--- ENVIÁS 4 BYTES (int)

t_fetch_req req;
req.pid = pid;
req.pc = pc;
send(fd_kernel_memory, &req, sizeof(t_fetch_req), 0); // <--- ENVIÁS 8 BYTES
*/

/* 
void op_fetch(int socket){
    t_fetch_req req;
    // ¡ACÁ ESTÁ! La memoria YA recibió el op_code en manejar_operacion
    // y acá intenta recibir sizeof(t_fetch_req) de nuevo.
    if (recv(socket, &req, sizeof(t_fetch_req), MSG_WAITALL) <= 0) { ... }
*/


/*char* pedir_instruccion_a_memoria(int pid, int pc) {
    // la operacion que se va a hacer
    op_code operacion = FETCH_INSTRUCCION;
    send(fd_kernel_memory, &operacion, sizeof(op_code), 0);

    // enviamos los datos como los espera el kernel memory
    t_fetch_req req;
    req.pid = pid;
    req.pc = pc;
    send(fd_kernel_memory, &req, sizeof(t_fetch_req), 0);

    // se recibe el tamaño de la cadena que devuelve el kernel memory
    int size_instruccion;
    recv(fd_kernel_memory, &size_instruccion, sizeof(int), MSG_WAITALL);
    log_info(logger, "El tamaño que recibí es %d", size_instruccion);
    // ahora si recibimos el texto de la instruccion
    char* instruccion = malloc(size_instruccion + 1);
    recv(fd_kernel_memory, instruccion, size_instruccion, MSG_WAITALL);
    instruccion[size_instruccion] = '\0';

    return instruccion;
}*/



/*char* pedir_instruccion_a_memoria(int pid, int pc) {
    // Enviar pedido (esto ya lo hacías bien)
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION); 
    agregar_a_paquete(paquete, &pid, sizeof(int)); 
    agregar_a_paquete(paquete, &pc, sizeof(int)); 
    enviar_paquete(paquete, fd_kernel_memory); 
    eliminar_paquete(paquete); 

    // RECIBIR RESPUESTA COMO PAQUETE
    t_list* respuesta = recibir_paquete(fd_kernel_memory); 
    if (respuesta == NULL) return NULL;
    
    char* instruccion_recibida = list_get(respuesta, 0); 
    
    // Hacemos un strdup porque vamos a destruir la lista
    char* instruccion = strdup(instruccion_recibida);
    
    list_destroy_and_destroy_elements(respuesta, free); 
    return instruccion; 
}*/



//TIENE QUE RECIBIR PAQUETE 
 /*t_contexto pedir_contexto_a_memoria(int pid) {
            int cod_pedir = PEDIR_CONTEXTO; 
            send(fd_kernel_memory, &cod_pedir, sizeof(int), 0);
            send(fd_kernel_memory, &pid, sizeof(int), 0);

            t_contexto contexto_recibido; // Variable local para recibir
    
            // Recibimos los bytes y los volcamos en la variable local
    recv(fd_kernel_memory, &contexto_recibido, sizeof(t_contexto), MSG_WAITALL);
    
    log_info(logger, "## PID: %d - Contexto recibido. PC inicial: %d", pid, contexto_recibido.PC);
    
    return contexto_recibido; // <--- IMPORTANTE: Devolver la copia
}*/

//Algo asi, VERIFICAR
t_contexto pedir_contexto_a_memoria(int pid) {
    t_paquete* paquete = crear_paquete(PEDIR_CONTEXTO);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);
    
   
    t_contexto contexto_recibido;
    if (recv(fd_kernel_memory, &contexto_recibido, sizeof(t_contexto), MSG_WAITALL) <= 0) {
        log_error(logger, "Error al recibir contexto de memoria");
    }
    
    log_info(logger, "DEBUG: sizeof(t_contexto) es %ld", (long)sizeof(t_contexto));
    log_info(logger, "## PID: %d - Contexto recibido. PC inicial: %d", pid, contexto_recibido.PC);

    return contexto_recibido;

}
    /*
char* pedir_instruccion_a_memoria(int pid, int pc) {
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);

    int size_instruccion = 0;
    
    // USAMOS MSG_WAITALL para que se quede clavado esperando los 4 bytes del int
    int bytes_recibidos = recv(fd_kernel_memory, &size_instruccion, sizeof(int), MSG_WAITALL);
    
    if (bytes_recibidos <= 0) {
        log_error(logger, "La Memoria se desconectó o tiró error");
        return NULL;
    }

    log_info(logger, "DEBUG: El tamaño real que llegó es %d", size_instruccion);

    if (size_instruccion <= 0) {
        log_error(logger, "Sigo recibiendo 0. El problema es el envío en Memoria.");
        return NULL;
    }

    char* instruccion = malloc(size_instruccion);
    recv(fd_kernel_memory, instruccion, size_instruccion, MSG_WAITALL);
    
    return instruccion;
}
*/



char* pedir_instruccion_a_memoria(int pid, int pc) {
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);
    
    int cod_op = recibir_operacion(fd_kernel_memory);
    if(cod_op != FETCH_INSTRUCCION){
        log_error(logger, "Cod op inesperado: %d", cod_op);
        return NULL;
    }
    log_info(logger, "DEBUG FETCH cod_op=%d", cod_op);//debug

    // No llames a recibir_operacion() acá si recibir_paquete ya lo gestiona
    t_list* args = recibir_paquete(fd_kernel_memory); 
    
    if (args == NULL || list_size(args) == 0) {
        log_error(logger, "Error al recibir la instrucción");
        return NULL;
    }

    char* instruccion = strdup((char*)list_get(args, 0));
    list_destroy_and_destroy_elements(args, free);

    log_info(logger, "log de prueba. si llega aca, entra a pedir instruccion");

    return instruccion;
}


/*
char* pedir_instruccion_a_memoria(int pid, int pc) {
    // 1. Armamos el paquete con la solicitud
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    
    // 2. Enviamos el paquete y liberamos memoria de la estructura
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);


    // 3. Esperamos el código de operación de la respuesta
    int cod_op = recibir_operacion(fd_kernel_memory);
    if (cod_op != FETCH_INSTRUCCION) { // Asumiendo que Memoria responde con el mismo código
        log_error(logger, "Se esperaba respuesta de FETCH, pero llegó el cod_op: %d", cod_op);
        return NULL;
    }

    // 4. Recibimos la lista con los datos (el payload)
    t_list* args = recibir_paquete(fd_kernel_memory);
    if (args == NULL || list_size(args) == 0) {
        log_error(logger, "Error al recibir la instrucción desde Memoria");
        if (args != NULL) list_destroy_and_destroy_elements(args, free);
        return NULL;
    }

    // 5. Extraemos el string de la instrucción
    // Hacemos strdup para copiar la cadena antes de destruir la lista
    char* instruccion = strdup((char*)list_get(args, 0));
    list_destroy_and_destroy_elements(args, free);

    return instruccion;
}
*/

/*
char* pedir_instruccion_a_memoria(int pid, int pc) {
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);

    int size_instruccion;
    if (recv(fd_kernel_memory, &size_instruccion, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(logger, "Error de conexión con Memoria");
        return NULL;
    }
 
    log_info(logger, "El tamaño que recibí es %d", size_instruccion);

    char* instruccion = malloc(size_instruccion); 
    recv(fd_kernel_memory, instruccion, size_instruccion, MSG_WAITALL);
    

    log_info(logger, "## FETCH: Recibida instrucción [%s] de tamaño %d", instruccion, size_instruccion);
    return instruccion;
}

*/


