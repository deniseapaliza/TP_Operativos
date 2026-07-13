#include "conexiones.h"

extern t_log* logger; // arreglo del problema logger, figuraba indefinido  


int recibir_entero(int socket) {
    int valor;
    if (recv(socket, &valor, sizeof(int), MSG_WAITALL) <= 0) {
        return -1; 
    }
    return valor;
}

char* recibir_string(int socket) {
    int tamanio;
    
    if (recv(socket, &tamanio, sizeof(int), MSG_WAITALL) <= 0) {
        return NULL;
    }

    char* texto_recibido = malloc(tamanio + 1);
    
    if (recv(socket, texto_recibido, tamanio, MSG_WAITALL) <= 0) {
        free(texto_recibido);
        return NULL;
    }

    texto_recibido[tamanio] = '\0';
    
    return texto_recibido;
}

t_contexto* recibir_contexto(int socket) {
    t_contexto* ctx = malloc(sizeof(t_contexto));

    ctx->pid = recibir_entero(socket);
	recv(socket, &(ctx->PC), sizeof(uint32_t), MSG_WAITALL);

    recv(socket, &(ctx->registros.AX), sizeof(uint8_t), MSG_WAITALL);
    recv(socket, &(ctx->registros.BX), sizeof(uint8_t), MSG_WAITALL);
    recv(socket, &(ctx->registros.CX), sizeof(uint8_t), MSG_WAITALL);
    recv(socket, &(ctx->registros.DX), sizeof(uint8_t), MSG_WAITALL);
	recv(socket, &(ctx->registros.EAX), sizeof(uint32_t), MSG_WAITALL);
    recv(socket, &(ctx->registros.EBX), sizeof(uint32_t), MSG_WAITALL);
    recv(socket, &(ctx->registros.ECX), sizeof(uint32_t), MSG_WAITALL);
    recv(socket, &(ctx->registros.EDX), sizeof(uint32_t), MSG_WAITALL);
    recv(socket, &(ctx->registros.SI), sizeof(uint32_t), MSG_WAITALL);
    recv(socket, &(ctx->registros.DI), sizeof(uint32_t), MSG_WAITALL);

    return ctx;
}

void destruir_contexto(t_contexto* ctx) {
     if (ctx != NULL) {
        if (ctx->tabla_de_segmentos != NULL) {
            list_destroy_and_destroy_elements(ctx->tabla_de_segmentos, free);
        }
        free(ctx);
    }
}

int recibir_operacion(int socket_cliente)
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

	int r1=recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
	log_debug(logger, "DEBUG recv size=%d resultado=%d", *size, r1);

	buffer = malloc(*size);

	int r2=recv(socket_cliente, buffer, *size, MSG_WAITALL);
	log_debug(logger, "DEBUG recv buffer resultado=%d", r2);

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
	//log_debug(logger, "DEBUG paquete size total=%d", size); 

	while(desplazamiento < size)
	{
		memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
		//log_debug(logger, "DEBUG item tamaño=%d", tamanio);
		desplazamiento+=sizeof(int);
		char* valor = malloc(tamanio);
		memcpy(valor, buffer+desplazamiento, tamanio);
		//log_debug(logger, "DEBUG item contenido=%s", valor); 
		desplazamiento+=tamanio;
		list_add(valores, valor);
	}
	free(buffer);
	return valores;
}

void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2 * sizeof(int);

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

t_paquete* crear_paquete(op_code codigo)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = codigo;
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
	int bytes = paquete->buffer->size + 2 * sizeof(int);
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

void* serializar_paquete(t_paquete* paquete, int bytes)
{
	void * magic = calloc(1, bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return magic;
}

//FUNCIONES CLIENTE

int esperar_cliente(int socket_servidor)
{
    int socket_cliente = accept(socket_servidor, NULL, NULL);

    if(socket_cliente == -1){
        perror("Error en acceptar");
        return -1;
    }

    return socket_cliente;
}

int crear_conexion(char *ip, char* puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;
	struct addrinfo *p;
	int socket_cliente;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	//hints.ai_flags = AI_PASSIVE; no necesario para cliente

	int rv = getaddrinfo(ip, puerto, &hints, &server_info);
    if (rv != 0) {
        printf("Error en getaddrinfo: %s\n", gai_strerror(rv));
        return -1;
    }
	// Ahora vamos a crear el socket.
	/*int socket_cliente = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);*/
	
	//Intenta conectarse repedtidamente hasta que lo consigue
    for(p = server_info; p != NULL; p = p->ai_next){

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

    if(p == NULL){
		return -1;
	}

	return socket_cliente;
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}

//FUNCIONES SERVIDOR

int iniciar_servidor(char* ip, char *puerto)
{
    int socket_servidor;
    struct addrinfo hints, *serverInfo;
    int opt = 1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int rv = getaddrinfo(ip, puerto, &hints, &serverInfo);
    if (rv != 0) {
        printf("Error en getaddrinfo: %s\n", gai_strerror(rv));
        return -1;
    }

    socket_servidor = socket(serverInfo->ai_family,
                              serverInfo->ai_socktype,
                              serverInfo->ai_protocol);

    if(socket_servidor == -1){
        perror("Error creando socket");
        freeaddrinfo(serverInfo);
        return -1;
    }

    setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if(bind(socket_servidor, serverInfo->ai_addr, serverInfo->ai_addrlen) == -1){
        perror("Error en bind");
        freeaddrinfo(serverInfo);
        close(socket_servidor);
        return -1;
    }

    if(listen(socket_servidor, SOMAXCONN) == -1){
        perror("Error en listen");
        freeaddrinfo(serverInfo);
        close(socket_servidor);
        return -1;
    }

    freeaddrinfo(serverInfo);

    return socket_servidor;
}
