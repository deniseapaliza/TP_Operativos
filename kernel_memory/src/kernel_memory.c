#include <utils/conexiones.h>


int main(int argc, char* argv[]) {
    saludar("kernel_memory");
    
    //INICIO EL KERNEL MEMORY
	logger = log_create("log.log", "KernelMemori", 1, LOG_LEVEL_DEBUG);

	int server_fd = iniciar_servidor();
	log_info(logger, "KerelMemori listo para recibir al cliente");
	int cliente_fd = esperar_cliente(server_fd);


    // LO PREPARO PARA RECIBIR MENSAJES
	t_list* lista;
	while (1) {
		int cod_op = recibir_operacion(cliente_fd);
		switch (cod_op) {
		case MENSAJE:
			recibir_mensaje(cliente_fd);
			break;
		case PAQUETE:
			lista = recibir_paquete(cliente_fd);
			log_info(logger, "Me llegaron los siguientes valores:\n");
			list_iterate(lista, (void*) iterator);
			break;
		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
	return EXIT_SUCCESS;
}

void iterator(char* value) {
	log_info(logger,"%s", value);
}