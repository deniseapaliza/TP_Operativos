#include <utils/conexiones.h>


int main(int argc, char* argv[]) {
    saludar("kernel_scheduler");
    int conexion;
	char* ip; 
	char* puerto;
	char* valor;

	t_log* loggerC; 
	t_config* config;


	loggerC = iniciar_logger();
	config = iniciar_config();

	ip = config_get_string_value(config, "IP");
	puerto = config_get_string_value(config, "PUERTO");
	valor = config_get_string_value(config, "CLAVE");

	log_info(loggerC, "VALOR leido de la config: %s", valor);

	leer_consola(loggerS);

	//LO CONECTO CON EL K MEMORI COMO SU SERVIDOR
	conexion = crear_conexion(ip, puerto);

	enviar_mensaje(valor,conexion);
	paquete(conexion);
	terminar_programa(conexion, logger, config);

    
    //INICIO EL KERNEL SCHEDULER COMO SERVIDOR
	logger = log_create("log.log", "KernelScheduler", 1, LOG_LEVEL_DEBUG);

	int server_fd = iniciar_servidor();
	log_info(logger, "KerelScheduler listo para recibir al cliente");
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