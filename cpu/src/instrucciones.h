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

void ejecutar_set(t_contexto* ctx, char* registro, int valor);



#endif