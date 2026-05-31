#ifndef MEMORY_STICKS_H
#define MEMORY_STICKS_H

#include "memory_utils.h"

// Dado una dirección física global, devuelve el stick y su base global
t_info_stick* obtener_stick_para_dir(uint32_t dir_fisica, int* base_stick_out);

// Lee/escribe en un stick específico (abre conexión, handshake, opera, cierra)
void*  leer_de_stick(t_info_stick* stick, int dir_local, int tamanio);
void   escribir_en_stick(t_info_stick* stick, int dir_local, void* datos, int tamanio);

// Lee/escribe en la memoria física global (puede abarcar varios sticks)
void*  leer_fisico(uint32_t dir_fisica, int tamanio);
void   escribir_fisico(uint32_t dir_fisica, void* datos, int tamanio);

#endif