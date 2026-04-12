#include <utils/conexiones.h>
#include <commons/config.h>
#include <commons/log.h>

t_log* logger; 
t_config* config;

int main(int argc, char* argv[]) {
    saludar("io");
    int conexion;
	char* ip; 
	char* puerto;
	char* valor;

	LOGGER = log_creat("io,log", IO, 1, LOG_LEVEL_INFO);
	config = config_create("io.config");


	ip = config_get_string_value(config, "IP_SCHEDULER");
	puerto = config_get_string_value(config, "PUERTO_SCHEDULER");

	//ME CONECTO CON EL SERVIDOR
	int fd_scheduler = crear_conexion(ip, puerto);
	if(fd_scheduler == -1){
		log_error(logger, "Error al conectar con Kernel Scheduler");
		return EXIT_FAILURE;
	}

	//LE DECIMOS QUE SOMOS EL CIENTE IO AL SERVIDOR
	t_modulo mi_identidad = MODULO_IO;

	send(fd_scheduler, &mi_identidad, sizeof(t_modulo), 0);
    log_info(logger, "Handshake enviado al Scheduler!");
	printf("IO conectado");
	/* Lo comento por ahora
	//SE QUEDA ESPERANDO ORDENES
    while(1) {
        int cod_op = recibir_operacion(fd_scheduler);
        if(cod_op == -1) break; // Se desconectó
    }
	*/

    return 0;
}
