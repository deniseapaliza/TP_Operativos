#ifndef CONEXIONES_H
#define CONEXIONES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <errno.h>

#include <commons/config.h>
#include <commons/log.h>

/**
 * Crea un socket servidor y lo deja escuchando
 * @param ip IP donde levantar el servidor
 * @param puerto Puerto donde escuchar conexiones
 * @return socket del servidor
 */
int iniciarServidor(char* ip, char* puerto);

/**
 * Espera la conexión de un cliente
 * @param socket_servidor
 * @return socket del cliente conectado
 */
int esperarCliente(int socket_servidor);

/**
 * Conecta a un servidor
 * @param ip IP del servidor
 * @param puerto Puerto del servidor
 * @return socket conectado
 */
int crearConexion(char* ip, char* puerto);

/**
 * Cierra un socket
 */
void liberarConexion(int socket);

#endif