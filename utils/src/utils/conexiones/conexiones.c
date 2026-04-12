
#include "conexiones.h"

//FUNCIONES CLIENTE

/*void* serializar_paquete(t_paquete* paquete, int bytes)
{
	void * magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return magic;
}
*/
int crear_conexion(char *ip, char* puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	int rv = getaddrinfo(ip, puerto, &hints, &server_info);
    if (rv != 0) {
        printf("Error en getaddrinfo: %s\n", gai_strerror(rv));
        return EXIT_FAILURE;
    }
	// Ahora vamos a crear el socket.
	/*int socket_cliente = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);*/
	
	//Intenta conectarse repedtidamente hasta que lo consigue
    for(p = serverInfo; p != NULL; p = p->ai_next){

        socket_cliente = socket(p->ai_family,
                                p->ai_socktype,
                                p->ai_protocol);

        if(socket_cliente == -1)
            continue;

        if(connect(socket_cliente, p->ai_addr, p->ai_addrlen) != -1)
            break;

        close(socket_cliente);
    }

	freeaddrinfo(server_info);

    if(p == NULL)
        return EXIT_FAILURE;

	return socket_cliente;
}
/*
void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);
}


void crear_buffer(t_paquete* paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

t_paquete* crear_paquete(void)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}

void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
}

void enviar_paquete(t_paquete* paquete, int socket_cliente)
{
	int bytes = paquete->buffer->size + 2*sizeof(int);
	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}

void eliminar_paquete(t_paquete* paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
} 
*/

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}

//FUNCIONES SERVIDOR

t_log* logger;

int iniciar_servidor(void)
{
	int socket_servidor;

	struct addrinfo hints, *servinfo, *p;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	int rv= getaddrinfo(NULL, PUERTO, &hints, &servinfo);
	if(rv != 0){
		printf("Error en getaddrinfo: %s\n", gai_strerror(rv));
		return EXIT_FAILURE;
	}

	// Creamos el socket de escucha del servidor
	int fd_conexion = socket(servinfo->ai_family,
                         	servinfo->ai_socktype,
                         	servinfo->ai_protocol);
    
	if(socket_servidor == -1){
        perror("Error creando socket");
        freeaddrinfo(serverInfo);
        return EXIT_FAILURE;
    }
	//Va o no?
	//setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

	// Asociamos el socket a un puerto
	//bind(fd_escucha, servinfo -> ai_addr, servinfo -> ai_addrlen);
    if(bind(socket_servidor, serverInfo->ai_addr, serverInfo->ai_addrlen) == -1){
        perror("Error en bind");
        freeaddrinfo(serverInfo);
        close(socket_servidor);
        return EXIT_FAILURE;
    }
	// Escuchamos las conexiones entrantes
	//listen(fd_escucha, SOMAXCONN);
    if(listen(socket_servidor, SOMAXCONN) == -1){
        perror("Error en listen");
        freeaddrinfo(serverInfo);
        close(socket_servidor);
        return EXIT_FAILURE;
    }

	freeaddrinfo(servinfo);

	return socket_servidor;
}

int esperar_cliente(int socket_servidor)
{
	// Aceptamos un nuevo cliente
	int socket_cliente = accept(fd_escucha, NULL, NULL);
	log_info(logger, "Se conecto un cliente!");

	return socket_cliente;
}

/*int recibir_operacion(int socket_cliente)
{
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}

void* recibir_buffer(int* size, int socket_cliente)
{
	void * buffer;

	recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
	buffer = malloc(*size);
	recv(socket_cliente, buffer, *size, MSG_WAITALL);

	return buffer;
}

void recibir_mensaje(int socket_cliente)
{
	int size;
	char* buffer = recibir_buffer(&size, socket_cliente);
	log_info(logger, "Me llego el mensaje %s", buffer);
	free(buffer);
}

t_list* recibir_paquete(int socket_cliente)
{
	int size;
	int desplazamiento = 0;
	void * buffer;
	t_list* valores = list_create();
	int tamanio;

	buffer = recibir_buffer(&size, socket_cliente);
	while(desplazamiento < size)
	{
		memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
		desplazamiento+=sizeof(int);
		char* valor = malloc(tamanio);
		memcpy(valor, buffer+desplazamiento, tamanio);
		desplazamiento+=tamanio;
		list_add(valores, valor);
	}
	free(buffer);
	return valores;
}
*/