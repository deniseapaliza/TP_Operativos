#ifndef INSTRUCCION_H
#define INSTRUCCION_H

#include "utils/conexiones/conexiones.h"
#include "utils/protocolos/protocolo.h"
#include "cpu_utils.h"
#include "cpu_conexiones.h"

tipo_de_codigo_ins obtener_codigo(char* operacion);




//------------------ EJECUCION DE INSTRUCCIONES ----------------------------

// Operaciones aritméticas
tipo_de_accion ejecutar_set(t_contexto* ctx, char* registro, char* valorPasado);
tipo_de_accion ejecutar_sum(t_contexto* ctx, char* reg_dest, char* reg_orig);
tipo_de_accion ejecutar_sub(t_contexto* ctx, char* reg_dest, char* reg_orig);

// Operaciones de memoria (Requieren interacción con Kernel)
tipo_de_accion ejecutar_mov_in(t_contexto* ctx, char* registro_destino);
tipo_de_accion ejecutar_mov_out(t_contexto* ctx, char* registro_origen);
tipo_de_accion ejecutar_copy_mem(t_contexto* ctx, char* registro_tamanio);
tipo_de_accion ejecutar_mem_alloc(t_contexto* ctx, char* id_seg_str, char* tamanio_str);
tipo_de_accion ejecutar_mem_free(t_contexto* ctx);


// Operaciones de flujo
tipo_de_accion ejecutar_jnz(t_contexto* ctx, char* registro, char* num_instruccion);


tipo_de_accion enviar_contexto_a_scheduler(t_contexto* ctx);
//tipo_de_accion enviar_nombre_mutex_a_scheduler(char* nombre);

//FALTAN LAS SYSCALLS
tipo_de_accion ejecutar_mutex_create(t_contexto* ctx, char* registro);
tipo_de_accion ejecutar_mutex_unlock(t_contexto* ctx, char* registro);
tipo_de_accion ejecutar_mutex_lock(t_contexto* ctx, char* registro);


// Funciones de IO
tipo_de_accion ejecutar_stdout(t_contexto* ctx, char* reg_dir, char* reg_tam);
tipo_de_accion ejecutar_stdin(t_contexto* ctx, char* reg_dir, char* reg_tam);
tipo_de_accion ejecutar_sleep(t_contexto* ctx, char* registro);

tipo_de_accion ejecutar_exit();
tipo_de_accion ejecutar_noop();
tipo_de_accion ejecutar_init_proc(t_contexto* ctx);



#endif





