#include <utils/hello.h>

int main(int argc, char* argv[]) {
    saludar("memory_stick");
   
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

    return 0;
}
