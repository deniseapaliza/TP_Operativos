#include "instrucciones.h"


tipo_de_codigo_ins obtener_codigo(char* operacion) {
    if (strcmp(operacion, "NOOP") == 0) return INS_NOOP;
    if (strcmp(operacion, "SET") == 0) return INS_SET;
    if (strcmp(operacion, "MOV_IN") == 0) return INS_MOV_IN;
    if (strcmp(operacion, "MOV_OUT") == 0) return INS_MOV_OUT;
    if (strcmp(operacion, "SUM") == 0) return INS_SUM;
    if (strcmp(operacion, "SUB") == 0) return INS_SUB;
    if (strcmp(operacion, "JNZ") == 0) return INS_JNZ;
    if (strcmp(operacion, "COPY_MEM") == 0) return INS_COPY_MEM;
    if (strcmp(operacion, "EXIT") == 0) return INS_EXIT;
}


//SET (Registro, Valor): Asigna al registro el valor pasado como parámetro.
void ejecutar_set(t_contexto* ctx, char* registro, int valor) { // lo ideal es cambiar if else if 
    if (strcmp(registro, "AX") == 0) {
        ctx->AX = (uint8_t)valor;
    } else if (strcmp(registro, "BX") == 0) {
        ctx->BX = (uint8_t)valor;
    } else if (strcmp(registro, "CX") == 0) {
        ctx->CX = (uint8_t)valor;
    } else if (strcmp(registro, "DX") == 0) {
        ctx->DX = (uint8_t)valor;
    } else if (strcmp(registro, "EAX") == 0) {
        ctx->EAX = (uint32_t)valor;
    } else if (strcmp(registro, "EBX") == 0) {
        ctx->EBX = (uint32_t)valor;
    } else if (strcmp(registro, "ECX") == 0) {
        ctx->ECX = (uint32_t)valor;
    } else if (strcmp(registro, "EDX") == 0) {
        ctx->EDX = (uint32_t)valor;
    } else if (strcmp(registro, "SI") == 0) {
        ctx->SI = (uint32_t)valor;
    } else if (strcmp(registro, "DI") == 0) {
        ctx->DI = (uint32_t)valor;
    }
}









