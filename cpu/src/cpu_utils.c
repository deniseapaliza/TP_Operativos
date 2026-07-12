#include "cpu_utils.h"


t_log* logger;
t_list* lista_de_sticks_conectados;

int fd_scheduler_procesos;
int fd_scheduler_interrupciones;
//int fd_scheduler;
int fd_kernel_memory;
int fd_memory_stick;


int id_cpu;
t_config* config;

int TAM_MAX_SEGMENTO_GLOBAL;


//------------------ BUSQUEDA DE REGISTROS ----------------------------

uint8_t* buscar_registro_8(t_contexto* ctx, char* nombre) {
    if (strcmp(nombre, "AX") == 0) return &(ctx->registros.AX);
    if (strcmp(nombre, "BX") == 0) return &(ctx->registros.BX);
    if (strcmp(nombre, "CX") == 0) return &(ctx->registros.CX);
    if (strcmp(nombre, "DX") == 0) return &(ctx->registros.DX);
    return NULL;
}

uint32_t* buscar_registro_32(t_contexto* ctx, char* nombre) {
    if (strcmp(nombre, "EAX") == 0) return &(ctx->registros.EAX);
    if (strcmp(nombre, "EBX") == 0) return &(ctx->registros.EBX);
    if (strcmp(nombre, "ECX") == 0) return &(ctx->registros.ECX);
    if (strcmp(nombre, "EDX") == 0) return &(ctx->registros.EDX);
    if (strcmp(nombre, "SI") == 0) return &(ctx->registros.SI);
    if (strcmp(nombre, "DI") == 0) return &(ctx->registros.DI);    
    if (strcmp(nombre, "PC")  == 0) return &(ctx->PC);  // FIX
    return NULL;
}


int calcular_tamanio_registro(char* registro) {
    if ((strcmp(registro, "AX") == 0)||(strcmp(registro, "BX") == 0)
        ||(strcmp(registro, "CX") == 0)||(strcmp(registro, "DX") == 0)){
        return 1;
    }
    if ((strcmp(registro, "EAX") == 0)||(strcmp(registro, "EBX") == 0)
        ||(strcmp(registro, "ECX") == 0) ||(strcmp(registro, "EDX") == 0)
        ||(strcmp(registro, "SI") == 0)||(strcmp(registro, "DI") == 0)){
        return 4;
    } else {
        return -1;
    }
}




void empaquetar_contexto(t_paquete* paquete, t_contexto* ctx) {
    if (ctx != NULL) {
        agregar_a_paquete(paquete, &(ctx->pid), sizeof(int));
        agregar_a_paquete(paquete, &(ctx->PC), sizeof(uint32_t));
        agregar_a_paquete(paquete, &(ctx->registros), sizeof(t_registros));
        int cant_seg = list_size(ctx->tabla_de_segmentos);
        agregar_a_paquete(paquete, &cant_seg, sizeof(int));
        for (int i = 0; i < cant_seg; i++) {
            t_segmento *seg = list_get(ctx->tabla_de_segmentos, i);
            agregar_a_paquete(paquete, seg, sizeof(t_segmento));
        }
    }
}




uint32_t traducir_de_logica_a_fisica(t_contexto* ctx, int dir_logica, int tamanio) {
    t_list* tabla = ctx->tabla_de_segmentos;

    int num_segmento = dir_logica / TAM_MAX_SEGMENTO_GLOBAL;
    int desplazamiento = dir_logica % TAM_MAX_SEGMENTO_GLOBAL;

    t_segmento* segmento_real = NULL;

    log_info(logger,"DI=%d TAM_MAX=%d -> segmento=%d offset=%d",dir_logica,TAM_MAX_SEGMENTO_GLOBAL,num_segmento,desplazamiento);// debug

    log_debug(logger,"Cantidad de segmentos: %d",list_size(tabla));// debug

    for (int i = 0; i < list_size(tabla); i++) {
        t_segmento* seg_actual = list_get(tabla, i);
        log_debug(logger,"SEG[%d]: id=%d base=%d limite=%d",i,seg_actual->id_segmento,seg_actual->base,seg_actual->limite); // debug
        if (seg_actual->id_segmento == num_segmento) {
            segmento_real = seg_actual;
            break;
        }
    }

   //para el segmentation Fault :o
    if (segmento_real == NULL) {
        return UINT32_MAX; //lo pongo porque se que en condicones normales nunca se va a devolver. curiosamente esto y -1 valen lo mismo por atras!
    }
    log_debug(logger,"DEBUG BOUNDS: desplazamiento=%d tamanio=%d limite_encontrado=%d id_encontrado=%d",
    desplazamiento, tamanio, segmento_real->limite, segmento_real->id_segmento); // debug
    if ((desplazamiento + tamanio) > segmento_real->limite) { 
        log_error(logger, "SEGFAULT en traduccion: offset=%d + tam=%d > limite=%d", 
        desplazamiento, tamanio, segmento_real->limite);//debug
        return UINT32_MAX;
    }

    int direccion_fisica = segmento_real->base + desplazamiento;

    return direccion_fisica;
}


void* leer_de_memoria(uint32_t fisica_inicial, int tamanio_total, int pid) {
    void* buffer = malloc(tamanio_total);
    int bytes_leidos = 0;
    uint32_t fisica_actual = fisica_inicial;

    while (bytes_leidos < tamanio_total) {
        t_conexion_stick* stick_encontrado = NULL;
        for(int i = 0; i < list_size(lista_de_sticks_conectados); i++) {
            t_conexion_stick* stick = list_get(lista_de_sticks_conectados, i);
            if (fisica_actual >= stick->base_fisica && fisica_actual < (stick->base_fisica + stick->tamanio)) {
                stick_encontrado = stick;
                break;
            }
        }
        if (stick_encontrado == NULL) {
            free(buffer);
            return NULL; 
        }
        int direccion_local = fisica_actual - stick_encontrado->base_fisica;
        int bytes_disponibles_en_stick = stick_encontrado->tamanio - direccion_local;
        int bytes_a_leer = tamanio_total - bytes_leidos;
        
        if (bytes_a_leer > bytes_disponibles_en_stick) {
            bytes_a_leer = bytes_disponibles_en_stick;
        }

        t_paquete* paquete = crear_paquete(OP_LECTURA);
        agregar_a_paquete(paquete, &direccion_local, sizeof(int));
        agregar_a_paquete(paquete, &bytes_a_leer, sizeof(int));
        enviar_paquete(paquete, stick_encontrado->socket);
        eliminar_paquete(paquete);
        op_code codigo = recibir_operacion(stick_encontrado->socket);
        if (codigo != RESPUESTA_DE_LECTURA) {
            free(buffer);
            return NULL;
        }
        t_list* respuesta = recibir_paquete(stick_encontrado->socket);
        void* valor_leido = list_get(respuesta, 0);
        memcpy(buffer + bytes_leidos, valor_leido, bytes_a_leer);

        log_info(logger, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %.*s", pid, fisica_actual, bytes_a_leer, (char*)valor_leido);

        list_destroy_and_destroy_elements(respuesta, free);
        bytes_leidos += bytes_a_leer;
        fisica_actual += bytes_a_leer;
    }
    return buffer;
}



bool escribir_en_memoria(uint32_t fisica_inicial, void* valor_a_escribir, int tamanio_total, int pid) {
    int bytes_escritos = 0;
    uint32_t fisica_actual = fisica_inicial;
    
    while (bytes_escritos < tamanio_total) {
        t_conexion_stick* stick_encontrado = NULL;
        log_debug(logger,
        "DEBUG ESCRITURA: fisica_actual=%u cant_sticks=%d",
        fisica_actual, list_size(lista_de_sticks_conectados)); // debug 
        for(int i = 0; i < list_size(lista_de_sticks_conectados); i++) {
            t_conexion_stick* stick = list_get(lista_de_sticks_conectados, i);
            if (fisica_actual >= stick->base_fisica && fisica_actual < (stick->base_fisica + stick->tamanio)) {
                stick_encontrado = stick;
                break;
            }
        }
        if (stick_encontrado == NULL) {
            return false; 
        }
        int direccion_local = fisica_actual - stick_encontrado->base_fisica;
        int bytes_disponibles_en_stick = stick_encontrado->tamanio - direccion_local;
        int bytes_a_escribir = tamanio_total - bytes_escritos;
        
        if (bytes_a_escribir > bytes_disponibles_en_stick) {
            bytes_a_escribir = bytes_disponibles_en_stick;
        }
        
        log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %.*s", pid, fisica_actual, bytes_a_escribir, (char*)(valor_a_escribir + bytes_escritos));

        t_paquete* paquete = crear_paquete(OP_ESCRITURA);
        agregar_a_paquete(paquete, &direccion_local, sizeof(int));
        agregar_a_paquete(paquete, &bytes_a_escribir, sizeof(int));
        agregar_a_paquete(paquete, valor_a_escribir + bytes_escritos, bytes_a_escribir);
        
        enviar_paquete(paquete, stick_encontrado->socket);
        eliminar_paquete(paquete);
        op_code codigo = recibir_operacion(stick_encontrado->socket);
        log_debug(logger,"DEBUG RESPUESTA STICK: codigo=%d esperado=%d",codigo,RESPUESTA_DE_ESCRITURA);//debug
        if (codigo != RESPUESTA_DE_ESCRITURA) {
            log_error(logger, "Respuesta incorrecta del stick");
            return false;
        }
        bytes_escritos += bytes_a_escribir;
        fisica_actual += bytes_a_escribir;
    }
    return true; 
}



