#ifndef CPU_CONEXIONES_H
#define CPU_CONEXIONES_H


#include "instrucciones.h"
#include "cpu_utils.h"

void conectar_a_scheduler();
void conectar_a_kernel_memory();
//void conectar_a_memory_stick(int id_cpu, t_config* config);


/**********************
CONEXIONES CON MEMORIA
***********************/

char* pedir_instruccion_a_memoria(int pid, int pc);
void enviar_contexto_a_memoria(t_contexto* ctx);
void pedir_config_a_memory();
void pedir_sticks_a_memoria();
t_contexto pedir_contexto_a_memoria(int pid);
void recibir_sticks(int socket);
void conectar_y_guardar_stick(char* ip, char* puerto, int tamanio, int base_fisica);


/**********************
CONEXIONES CON SCHEDULER
***********************/
void solicitar_syscall_al_kernel(int pid, char** tokens);
void pedir_desalojo_al_scheduler(t_contexto *ctx, t_motivo_desalojo motivo);



#endif



