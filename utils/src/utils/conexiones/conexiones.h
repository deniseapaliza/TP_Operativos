#ifndef UTILS_H_
#define UTILS_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <errno.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include<commons/config.h>
#include<commons/log.h>
#include<commons/collections/list.h>
#include<assert.h>
#include<pthread.h>

typedef enum
{
	MENSAJE,
	PAQUETE
}op_code;

typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;

typedef enum { 
	MODULO_CPU=1, 
	MODULO_SCHEDULER=2, 
	MODULO_MEMORIA=3, 
	MODULO_IO=4, 
	MODULO_SWAP=5, 
	MODULO_MSTICK=6 
} t_modulo;

//FUNCIONES SERVIDOR
extern t_log* logger;

void* recibir_buffer(int*, int);

int iniciar_servidor(char* ip, char* puerto);
int esperar_cliente(int socket_servidor);
//t_list* recibir_paquete(int);
//void recibir_mensaje(int);
//int recibir_operacion(int);



//FUNCIONES CLIENTE
int crear_conexion(char* ip, char* puerto);
//void enviar_mensaje(char* mensaje, int socket_cliente);
//t_paquete* crear_paquete(void);
//void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
//void enviar_paquete(t_paquete* paquete, int socket_cliente);
void liberar_conexion(int socket_cliente);
//void eliminar_paquete(t_paquete* paquete);

#endif 
