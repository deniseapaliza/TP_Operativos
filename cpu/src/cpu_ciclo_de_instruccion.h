#ifndef CPU_CICLO_DE_INSTRUCCION_H_
#define CPU_CICLO_DE_INSTRUCCION_H_

#include "utils/protocolos/protocolo.h"
#include "instrucciones.h"
#include "cpu_conexiones.h"
#include "cpu_utils.h"



tipo_de_accion ejecutar_instruccion(t_contexto* ctx, char** tokens);
void ejecutar_ciclo_instruccion(t_contexto* ctx);
int check_interrupt();
uint32_t traducir_de_logica_a_fisica(t_contexto* ctx, int dir_logica, int limite);

#endif



