#ifndef CPU_CONEXIONES_H
#define CPU_CONEXIONES_H


#include "instrucciones.h"
#include "cpu_utils.h"

void conectar_a_scheduler(int id_cpu, t_config* config);
void conectar_a_kernel_memory(int id_cpu, t_config* config);
void conectar_a_memory_stick(int id_cpu, t_config* config);

char* pedir_instruccion_a_memoria(int pid, int pc);
void solicitar_syscall_al_kernel(int pid, char** tokens);
void enviar_contexto_a_memoria(t_contexto* ctx);
t_contexto pedir_contexto_a_memoria(int pid);
void recibir_sticks(int socket);
void devolver_proceso_al_kernel(t_contexto* ctx, t_motivo_desalojo motivo);
void conectar_y_guardar_stick(char* ip, char* puerto, int tamanio, int base_fisica);
void pedir_sticks_a_memoria();

#endif



