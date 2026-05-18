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
#include "cpu_utils.h"

tipo_de_codigo_ins obtener_codigo(char* operacion);

//------------------ EJECUCION DE INSTRUCCIONES ----------------------------

// Operaciones aritméticas
void ejecutar_set(t_contexto* ctx, char* registro, char* valorPasado);
void ejecutar_sum(t_contexto* ctx, char* reg_dest, char* reg_orig);
void ejecutar_sub(t_contexto* ctx, char* reg_dest, char* reg_orig);

// Operaciones de memoria (Requieren interacción con Kernel)
void ejecutar_mov_in(t_contexto* ctx, char* reg, int direccion);
void ejecutar_mov_out(t_contexto* ctx, int direccion, char* reg);
//copy_mem

// Operaciones de flujo
void ejecutar_jnz(t_contexto* ctx, char* registro, char* num_instruccion);


void enviar_contexto_a_scheduler(t_contexto* ctx);
void enviar_nombre_mutex_a_scheduler(char* nombre);

//FALTAN LAS SYSCALLS
void ejecutar_mutex_create(t_contexto* ctx, char* registro);
void ejecutar_mutex_unlock(t_contexto* ctx, char* registro);
void ejecutar_mutex_lock(t_contexto* ctx, char* registro);


// Funciones de IO
void ejecutar_stdout(t_contexto* ctx, char* reg_dir, char* reg_tam);
void ejecutar_stdin(t_contexto* ctx, char* reg_dir, char* reg_tam);
void ejecutar_sleep(t_contexto* ctx, char* registro);

#endif





