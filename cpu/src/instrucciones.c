#include "instrucciones.h"

/* 
DISCLAIMER:
por consigna se asume que los parametros que reciban las instrucciones van a ser apropiados
y los tipos van a matchear con sus respectivas operaciones
*/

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

//------------------ EJECUCION DE INSTRUCCIONES ----------------------------

//SET (Registro, Valor): Asigna al registro el valor pasado como parámetro.
void ejecutar_set(t_contexto* ctx, char* nombre_reg, char *valor {
    //atoi(valor) //VER QUE ME OLVIDE COMO ERA LODEL ATOI
    // vemos si matchea con los de 8 bits
    uint8_t* reg8 = buscar_registro_8(ctx, nombre_reg);
    if (reg8 != NULL) {
        *reg8 = valor; 
        log_info(logger, "PID: %d - SET %s = %u", ctx->pid, nombre_reg, *reg8);
        return;
    }

    // si no estaba debe entrar si o si por aca. en ls vonsigna acallara que se llaman con paarametros validos
    uint32_t* reg32 = buscar_registro_32(ctx, nombre_reg);
    if (reg32 != NULL) {
        *reg32 = valor;
        log_info(logger, "PID: %d - SET %s = %u", ctx->pid, nombre_reg, *reg32);
        return;
    }

}

// SUM (Registro Destino, Registro Origen): Suma al Registro Destino el Registro Origen y
// deja el resultado en el Registro Destino.  AX=1    BX= 2   ->   BX=3
void ejecutar_sum(t_contexto* ctx, char* reg_dest, char* reg_orig) {
    
    //si llegan registros de 8 bits (se) un disclaimer tiene que ser si o si este caso o el presetado
    //a continuacion en el condicional
    uint8_t* reg_orig_de_8 = buscar_registro_8(ctx, reg_orig);
    uint8_t* reg_dest_de_8 = buscar_registro_8(ctx, reg_dest);
    if (reg_orig_de_8 != NULL && reg_dest_de_8 != NULL) {
        *reg_dest_de_8 += *reg_orig_de_8;
        log_info(logger, "PID: %d - Ejecutando: SUM - Destino: %s, Origen: %s", ctx->pid, reg_dest, reg_orig);
    }

    uint32_t* reg_orig_de_32 = buscar_registro_32 (ctx, reg_dest);
    uint32_t* reg_dest_de_32 = buscar_registro_32 (ctx, reg_orig);
    if(reg_orig_de_32g){
        *reg_orig_de_32 += *reg_dest_de_32;
        log_info(logger, "PID: %d - Ejecutando: SUM - Destino: %s, Origen: %s", ctx->pid, reg_dest, reg_orig);   
    }
    
    
//SUB (Registro Destino, Registro Origen): Resta al Registro Destino el Registro Origen
// y deja el resultado en el Registro Destino.
void ejecutar_sub(t_contexto* ctx, char* reg_dest, char* reg_orig) {
    
    //si llegan registros de 8 bits (se) un disclaimer tiene que ser si o si este caso o el presetado
    //a continuacion en el condicional
    uint8_t* reg_orig_de_8 = buscar_registro_8(ctx, reg_orig);
    uint8_t* reg_dest_de_8 = buscar_registro_8(ctx, reg_dest);
    if (reg_orig_de_8 != NULL && reg_dest_de_8 != NULL) {
        *reg_dest_de_8 -= *reg_orig_de_8;
        log_info(logger, "PID: %d - Ejecutando: SUB - Destino: %s, Origen: %s", ctx->pid, reg_dest, reg_orig);
    }

    uint32_t* reg_orig_de_32 = buscar_registro_32 (ctx, reg_dest);
    uint32_t* reg_dest_de_32 = buscar_registro_32 (ctx, reg_orig);
    if(reg_orig_de_32g){
        *reg_dest_de_32 -= *reg_orig_de_32;
        log_info(logger, "PID: %d - Ejecutando: SUB - Destino: %s, Origen: %s", ctx->pid, reg_dest, reg_orig);   
    }    

//JNZ (Registro, Instrucción): Si el valor del registro es distinto de cero, 
//actualiza el program counter al número de instrucción pasada por parámetro.
void ejecutar_jnz(t_contexto* ctx, char* reg_dest, char* reg_orig) { 

    
}



uint8_t* buscar_registro_8(t_contexto* ctx, char* nombre) {
    if (strcmp(nombre, "AX") == 0) return &(ctx->registro.AX);
    if (strcmp(nombre, "BX") == 0) return &(ctx->registro.BX);
    if (strcmp(nombre, "CX") == 0) return &(ctx->registro.CX);
    if (strcmp(nombre, "DX") == 0) return &(ctx->registro.DX);
    return NULL;
}

uint32_t* buscar_registro_32(t_contexto* ctx, char* nombre) {
    if (strcmp(nombre, "EAX") == 0) return &(ctx->registro.EAX);
    if (strcmp(nombre, "EBX") == 0) return &(ctx->registro.EBX);
    if (strcmp(nombre, "ECX") == 0) return &(ctx->registro.ECX);
    if (strcmp(nombre, "EDX") == 0) return &(ctx->registro.EDX);
    if (strcmp(nombre, "SI") == 0) return &(ctx->registro.SI);
    if (strcmp(nombre, "PC") == 0) return &(ctx->registro.DI);    
    return NULL;
}



