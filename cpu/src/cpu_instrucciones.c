#include "cpu_instrucciones.h"

/*

void ejecutar_instruccion(t_contexto* ctx, char** tokens) {
    char* operacion = tokens[0];

    if (strcmp(operacion, "SET") == 0) {
        ejecutar_set(ctx, tokens[1], atoi(tokens[2]));
    } 
    else if (strcmp(operacion, "SUM") == 0) {
        ejecutar_sum(ctx, tokens[1], tokens[2]);
    }
    // ... etc ...
}
void ejecutar_sum(t_contexto* ctx, char* reg_dest, char* reg_orig) {
    uint32_t val_dest = get_valor_registro(ctx, reg_dest);
    uint32_t val_orig = get_valor_registro(ctx, reg_orig);
    set_valor_registro(ctx, reg_dest, val_dest + val_orig);
}

void ejecutar_sub(t_contexto* ctx, char* reg_dest, char* reg_orig) {
    uint32_t val_dest = get_valor_registro(ctx, reg_dest);
    uint32_t val_orig = get_valor_registro(ctx, reg_orig);
    set_valor_registro(ctx, reg_dest, val_dest - val_orig);
}

void ejecutar_set(t_contexto* ctx, char* registro, int valor) {
    if (strcmp(registro, "AX") == 0) ctx->AX = valor;
    else if (strcmp(registro, "BX") == 0) ctx->BX = valor;
}

void ejecutar_sum(t_contexto* ctx, char* reg_dest, char* reg_orig) {
    // Aquí implementas la suma sumando valores de los registros
}

uint32_t get_valor_registro(t_contexto* ctx, char* reg) {
    if (strcmp(reg, "AX") == 0) return (uint32_t)ctx->AX;
    if (strcmp(reg, "BX") == 0) return (uint32_t)ctx->BX;
    if (strcmp(reg, "CX") == 0) return (uint32_t)ctx->CX;
    if (strcmp(reg, "DX") == 0) return (uint32_t)ctx->DX;
    if (strcmp(reg, "EAX") == 0) return ctx->EAX;
    if (strcmp(reg, "EBX") == 0) return ctx->EBX;
    if (strcmp(reg, "ECX") == 0) return ctx->ECX;
    if (strcmp(reg, "EDX") == 0) return ctx->EDX;
    if (strcmp(reg, "SI") == 0) return ctx->SI;
    if (strcmp(reg, "DI") == 0) return ctx->DI;
    return 0; // O manejar error
}

void set_valor_registro(t_contexto* ctx, char* reg, uint32_t valor) {
    if (strcmp(reg, "AX") == 0) ctx->AX = (uint8_t)valor;
    else if (strcmp(reg, "BX") == 0) ctx->BX = (uint8_t)valor;
    else if (strcmp(reg, "CX") == 0) ctx->CX = (uint8_t)valor;
    else if (strcmp(reg, "DX") == 0) ctx->DX = (uint8_t)valor;
    else if (strcmp(reg, "EAX") == 0) ctx->EAX = valor;
    else if (strcmp(reg, "EBX") == 0) ctx->EBX = valor;
    else if (strcmp(reg, "ECX") == 0) ctx->ECX = valor;
    else if (strcmp(reg, "EDX") == 0) ctx->EDX = valor;
    else if (strcmp(reg, "SI") == 0) ctx->SI = valor;
    else if (strcmp(reg, "DI") == 0) ctx->DI = valor;
}

*/


