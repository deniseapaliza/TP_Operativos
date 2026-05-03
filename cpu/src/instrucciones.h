#ifndef INSTRUCCION_H
#define INSTRUCCION_H
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>


#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/string.h>

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"
#include "cpu_ciclo_de_instruccion.h"

tipo_de_codigo_ins obtener_codigo(char* operacion);


// Función principal que el decode llamará
void ejecutar_instruccion(t_contexto* ctx, char** tokens);

//------------------ EJECUCION DE INSTRUCCIONES ----------------------------

// Operaciones aritméticas
void ejecutar_set(t_contexto* ctx, char* registro, int valorPasado);
void ejecutar_sum(t_contexto* ctx, char* reg_dest, char* reg_orig);
void ejecutar_sub(t_contexto* ctx, char* reg_dest, char* reg_orig);

// Operaciones de memoria (Requieren interacción con Kernel)
void ejecutar_mov_in(t_contexto* ctx, char* reg, int direccion);
void ejecutar_mov_out(t_contexto* ctx, int direccion, char* reg);
//copy_mem

// Operaciones de flujo
void ejecutar_jnz(t_contexto* ctx, char* registro, char* num_instruccion);


//FALTAN LAS SYSCALLS
void ejecutar_mutex_create(t_contexto* ctx, char* registro);
void ejecutar_mutex_unlock(t_contexto* ctx, char* registro);
void ejecutar_mutex_lock(t_contexto* ctx, char* registro);
void ejecutar_sleep(t_contexto* ctx, char* registro);


//------------------ BUSQUEDA DE REGISTROS ----------------------------
uint8_t* buscar_registro_8(t_contexto* ctx, char* nombre);
uint32_t* buscar_registro_32(t_contexto* ctx, char* nombre);

#endif