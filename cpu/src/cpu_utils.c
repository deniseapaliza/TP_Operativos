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

    for (int i = 0; i < list_size(tabla); i++) {
        t_segmento* seg_actual = list_get(tabla, i);
        if (seg_actual->id_segmento == num_segmento) {
            segmento_real = seg_actual;
            break;
        }
    }

   //para el segmentation Fault :o
    if (segmento_real == NULL) {
        return UINT32_MAX; //lo pongo porque se que en condicones normales nunca se va a devolver. curiosamente esto y -1 valen lo mismo por atras!
    }
    if ((desplazamiento + tamanio) > segmento_real->limite) { 
        return UINT32_MAX;
    }

    int direccion_fisica = segmento_real->base + desplazamiento;

    return direccion_fisica;
}






