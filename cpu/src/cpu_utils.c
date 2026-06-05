#include "cpu_utils.h"


t_log* logger;
t_list* lista_de_sticks_conectados;
t_list* lista_de_sticks_conectados;
t_log* logger;


int fd_scheduler;
int fd_kernel_memory;
int fd_memory_stick;


int id_cpu;

t_config* config;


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













