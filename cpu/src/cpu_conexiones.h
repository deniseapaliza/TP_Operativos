#ifndef CPU_CONEXIONES_H
#define CPU_CONEXIONES_H
#include "instrucciones.h"

void conectar_a_scheduler(int id_cpu, t_config* config);
void conectar_a_kernel_memory(int id_cpu, t_config* config);
void conectar_a_memory_stick(int id_cpu, t_config* config);




#endif



