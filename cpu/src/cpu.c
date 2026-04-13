#include <utils/conexiones.h>
#include <commons/log.h>
#include <commons/config.h>
#include <stdlib.h>


 
int main(int argc, char* argv[]) {
    saludar("cpu");

    int conexion;
	char* ip; 
	char* puerto;
	char* valor;

	t_log* loggerC; 
	t_config* config;

    loggerC= log_create ("cpu.log", cpu, true, LOG_LEVEL_INFO);
	config = config_create("cpu.config");
//	loggerC = iniciar_logger();
//	config = iniciar_config();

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
}


/*
#include <utils/conexiones.h>
#include <commons/config.h>
#include <commons/log.h>

int main(int argc, char* argv[]) {
    // 1. Validar que pasaste el ID por consola (ej: ./cpu cpu.config CPU_A)
    if(argc < 3) {
        return EXIT_FAILURE;
    }
    
    char* path_config = argv[1];
    char* id_cpu = argv[2];

    // 2. Logs y Config (Nombre de log dinámico: CPU_A.log) [cite: 254]
    char* nombre_log = string_from_format("%s.log", id_cpu);
    t_log* logger = log_create(nombre_log, id_cpu, 1, LOG_LEVEL_INFO);
    t_config* config = config_create(path_config);

    // 3. Leer datos del config [cite: 355]
    char* ip_k = config_get_string_value(config, "IP_KERNEL");
    char* puerto_k = config_get_string_value(config, "PUERTO_KERNEL");
    char* ip_m = config_get_string_value(config, "IP_MEMORIA");
    char* puerto_m = config_get_string_value(config, "PUERTO_MEMORIA");

    // 4. Doble conexión obligatoria 
    int fd_kernel = crear_conexion(ip_k, puerto_k);
    int fd_memoria = crear_conexion(ip_m, puerto_m);

    if(fd_kernel == -1 || fd_memoria == -1) {
        log_error(logger, "Fallo al conectar CPU");
        return EXIT_FAILURE;
    }

    log_info(logger, "## CPU %s conectada a Kernel y Memoria", id_cpu);

    // 5. El bucle "Inmortal" (Ciclo de Instrucción) [cite: 253, 257]
    while(1) {
        int cod_op = recibir_operacion(fd_kernel);
        if(cod_op == -1) {
            log_error(logger, "Kernel desconectado");
            break; 
        }
        // Acá es donde la CPU trabajará en serio más adelante
    }

    return 0;
}
*/




