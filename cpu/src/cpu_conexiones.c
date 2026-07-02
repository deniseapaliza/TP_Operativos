#include "cpu_conexiones.h"


void pedir_sticks_a_memoria(){
    op_code op = PEDIR_STICKS;
    send(fd_kernel_memory, &op, sizeof(op_code), 0);
    int cod_op = recibir_operacion(fd_kernel_memory);
    
    if(cod_op != RESPUESTA_STICKS) { 
        log_error(logger, "Esperaba RESPUESTA_STICKS y recibi %d", cod_op);
        return;
    }

    t_list* lista_de_sticks = recibir_paquete(fd_kernel_memory);
    if(lista_de_sticks == NULL || list_size(lista_de_sticks) == 0) {
        log_error(logger, "Error al recibir los sticks.");
        return;
    }

    int cant_total = *(int*) list_get(lista_de_sticks, 0);
    
    int sticks_ya_conectados = list_size(lista_de_sticks_conectados);
    if (cant_total > sticks_ya_conectados) {
        log_info(logger, "Se detectaron %d sticks nuevos. Conectando...", cant_total - sticks_ya_conectados);
        
        int indice = 1; 
        int base_acumulada = 0;
        for(int i = 0; i < sticks_ya_conectados; i++) {
            indice += 2;
            int tamanio = *(int*) list_get(lista_de_sticks, indice++);
            base_acumulada += tamanio;
        }
        
        for(int i = sticks_ya_conectados; i < cant_total; i++) {
            char* ip = list_get(lista_de_sticks, indice++);     
            char* puerto = list_get(lista_de_sticks, indice++);   
            int tamanio = *(int*) list_get(lista_de_sticks, indice++);
            conectar_y_guardar_stick(ip, puerto, tamanio, base_acumulada);
            base_acumulada += tamanio;
        }
    }

    /*
    log_info(logger, "Recibi %d memory sticks", cant);

    int indice = 1; 
    int base_acumulada = 0;
    int base_fisica_de_este_stick;

    for(int i = 0; i < cant; i++) {
                                                                        
        char* ip = list_get(lista_de_sticks, indice++);     
        char* puerto = list_get(lista_de_sticks, indice++);   
        int tamanio = *(int*) list_get(lista_de_sticks, indice++);

        base_fisica_de_este_stick = base_acumulada; 
        base_acumulada = base_acumulada + tamanio; 

        conectar_y_guardar_stick(ip, puerto, tamanio, base_fisica_de_este_stick);
    }
    */

    list_destroy_and_destroy_elements(lista_de_sticks, free);
}




void conectar_y_guardar_stick(char* ip, char* puerto, int tamanio, int base_fisica) {
    
    int nuevo_socket = crear_conexion(ip, puerto); 
    
    if(nuevo_socket == -1) {
        log_error(logger, "Falló la conexión al stick %s:%s", ip, puerto);
        return;
    }
    
    t_modulo mi_identidad = MOD_CPU_PROCESOS;
    send(nuevo_socket, &mi_identidad, sizeof(t_modulo), 0);
    send(nuevo_socket, &id_cpu, sizeof(int), 0);

    t_conexion_stick* info = malloc(sizeof(t_conexion_stick));
    info->socket = nuevo_socket;
    info->tamanio = tamanio;
    info->base_fisica = base_fisica;

    list_add(lista_de_sticks_conectados, info);
    
    log_info(logger, "Conectado al memory stick!!!!!! Base: %d, Tamaño: %d", base_fisica, tamanio);
}



void conectar_a_kernel_memory() {
	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);   
    
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}

	t_modulo mi_identidad = MOD_CPU_PROCESOS;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0);
    send(fd_kernel_memory, &id_cpu, sizeof(int), 0);
	log_info(logger, "CPU %d conectada al Kernel Memory", id_cpu);

	//t_paquete* paquete = crear_paquete(PEDIR_STICKS); 
	//enviar_paquete(paquete, fd_kernel_memory);
	//eliminar_paquete(paquete);
    
    pedir_config_a_memory();
    pedir_sticks_a_memoria(); //este es opcional porque tranquilamente cou podria arrancar con la lsita vacia y pedir a medida que necesite
}

void pedir_config_a_memory(){
    op_code op = OBTENER_SEGMENT_MAX_SIZE;
    send(fd_kernel_memory, &op, sizeof(op_code), 0);

    TAM_MAX_SEGMENTO_GLOBAL = recibir_entero(fd_kernel_memory); 

    log_info(logger, "El tamaño max de segmento es %d", TAM_MAX_SEGMENTO_GLOBAL);
}

void conectar_a_scheduler(){

	char* ip = config_get_string_value(config, "IP_SCHEDULER");
	char* puerto = config_get_string_value(config, "PUERTO_SCHEDULER");
	
	fd_scheduler_procesos = crear_conexion(ip, puerto);
	if(fd_scheduler_procesos == -1){
		log_error(logger, "Error al conectar con Kernel Scheduler");
		exit(EXIT_FAILURE);
	}

	//LE DECIMOS QUE SOMOS EL CIENTE CPU AL SERVIDOR
	t_modulo mi_identidad = MOD_CPU_PROCESOS;

	send(fd_scheduler_procesos, &mi_identidad, sizeof(t_modulo), 0);//Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    send(fd_scheduler_procesos, &id_cpu, sizeof(int), 0);
	log_info(logger, "CPU %d conectada al Kernel Scheduler (PROCESOS)", id_cpu);
	
    fd_scheduler_interrupciones = crear_conexion(ip, puerto);
    t_modulo mi_identidad_int = MOD_CPU_INTERRUPCIONES;
    send(fd_scheduler_interrupciones, &mi_identidad_int, sizeof(t_modulo), 0);
    send(fd_scheduler_interrupciones, &id_cpu, sizeof(int), 0);
    log_info(logger, "CPU %d conectada al Kernel Scheduler (INTERRUPCIONES)", id_cpu);

    usleep(100000); //REVISAR
}

/*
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
    send(fd_memory_stick, &id_cpu, sizeof(int), 0);

    log_info(logger, "CPU %d conectada a Memory Stick", id_cpu);

	//SE QUEDA ESPERANDO ORDENES
	
    while(1) {
        int cod_op = recibir_operacion(fd_memory_stick);
        if(cod_op == -1) break; // Se desconectó
    }
	
	//close(fd_memory_stick);

*/
/*
void finalizar_ejecucion_en_cpu(t_contexto* ctx, t_motivo_desalojo motivo) {
    t_paquete* paquete = crear_paquete(DEVOLUCION_EXIT);
    empaquetar_contexto(paquete, ctx);
    agregar_a_paquete(paquete, &motivo, sizeof(int));
    enviar_paquete(paquete, fd_scheduler);
    eliminar_paquete(paquete);
}


void enviar_desalojo(t_contexto* ctx, t_motivo_desalojo motivo) {
    t_paquete* paquete = crear_paquete(motivo);
    empaquetar_contexto(paquete, ctx);
    agregar_a_paquete(paquete, &motivo, sizeof(int));
    enviar_paquete(paquete, fd_scheduler);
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

    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);
}


void enviar_contexto_a_memoria(t_contexto* ctx) {
	t_paquete* paquete = crear_paquete(GUARDAR_CONTEXTO);

	empaquetar_contexto(paquete, ctx);

	enviar_paquete(paquete, fd_kernel_memory);

	eliminar_paquete(paquete);
    
	log_debug(logger, "## PID: %d - Contexto actualizado en Memoria", ctx->pid);
}




t_contexto pedir_contexto_a_memoria(int pid) {
    t_contexto contexto_de_error;
    contexto_de_error.pid = -1;
    contexto_de_error.tabla_de_segmentos = NULL;

    t_paquete* paquete = crear_paquete(PEDIR_CONTEXTO);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);
    
    int cod_op = recibir_operacion(fd_kernel_memory);
    if(cod_op != CONTEXTO) {
        log_error(logger, "No se recibió contexto o no es válido");
        return contexto_de_error;
    }

    t_list* args = recibir_paquete(fd_kernel_memory);

    if (args == NULL) {
        log_error(logger, "Recibir_paquete devolvió NULL");
        return contexto_de_error;
    }

    int indice = 0;
   
    t_contexto contexto_recibido;
    
    contexto_recibido.pid = *(int*)list_get(args, indice++);
    contexto_recibido.PC = *(uint32_t*)list_get(args, indice++);
    contexto_recibido.registros = *(t_registros*)list_get(args, indice++);

    contexto_recibido.tabla_de_segmentos = list_create();
    int cant_segmentos = *(int*)list_get(args, indice++);

    for(int i = 0; i < cant_segmentos; i++) {
        t_segmento* seg = malloc(sizeof(t_segmento));
        seg->id_segmento = *(int*)list_get(args, indice++);
        seg->base = *(int*)list_get(args, indice++);
        seg->limite = *(int*)list_get(args, indice++);
        
        list_add(contexto_recibido.tabla_de_segmentos, seg);
    }

    list_destroy_and_destroy_elements(args, free);

    
    log_debug(logger, "DEBUG: sizeof(t_contexto) es %ld", (long)sizeof(t_contexto));
    log_info(logger, "## PID: %d - Contexto recibido. PC inicial: %d", pid, contexto_recibido.PC);
    log_debug(logger, "DEBUG PEDIR: Recibí de memoria PID: %d, PC: %d, AX: %d, BX: %d", contexto_recibido.pid, contexto_recibido.PC, contexto_recibido.registros.AX, contexto_recibido.registros.BX);

    return contexto_recibido;

}
   


char* pedir_instruccion_a_memoria(int pid, int pc) {
    
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);
    
    int cod_op = recibir_operacion(fd_kernel_memory);

    
    if(cod_op == NO_HAY_INSTRUCCION) {
        log_info(logger, "No se recibio nunguna instrucción o no habia proceso");
        return strdup("EXIT");
    }
    
    if(cod_op != FETCH_INSTRUCCION){
        log_error(logger, "Cod op inesperado: %d", cod_op);
        return strdup("ERROR");
    }

    log_debug(logger, "DEBUG FETCH cod_op=%d", cod_op);//debug

    t_list* args = recibir_paquete(fd_kernel_memory);
    
    if (args == NULL || list_size(args) == 0) {
        log_error(logger, "Error al recibir la instrucción (lista vacía)");
        return strdup("ERROR");
    }
    
    char* instruccion = strdup((char*)list_get(args, 0));
    list_destroy_and_destroy_elements(args, free);

    return instruccion;
}


void pedir_desalojo_al_scheduler(t_contexto *ctx, t_motivo_desalojo motivo) {
    t_paquete *paquete = crear_paquete(DESALOJO_PROCESO);

    int pid;
    if(ctx != NULL){
        pid = ctx->pid;
    }else{
        pid = -1;
    }
    
    agregar_a_paquete(paquete, &pid, sizeof(int));

    if (ctx != NULL) {
        agregar_a_paquete(paquete, &(ctx->PC), sizeof(uint32_t));
        agregar_a_paquete(paquete, &(ctx->registros), sizeof(t_registros));
        int cant_seg = list_size(ctx->tabla_de_segmentos);
        agregar_a_paquete(paquete, &cant_seg, sizeof(int));
        for (int i = 0; i < cant_seg; i++) {
            t_segmento *seg = list_get(ctx->tabla_de_segmentos, i);
            agregar_a_paquete(paquete, seg, sizeof(t_segmento));
        }
    }

    agregar_a_paquete(paquete, &motivo, sizeof(t_motivo_desalojo));

    enviar_paquete(paquete, fd_scheduler_procesos);
    eliminar_paquete(paquete);
}



