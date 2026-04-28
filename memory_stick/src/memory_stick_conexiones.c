#include "memory_stick_conexiones.h"



void conectar_a_kernel_memory(t_config* config, int tamanio_memoria){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE MEMORY STICK AL SERVIDOR
	t_modulo mi_identidad = MOD_MEMORY_STICK;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0); //Para el siguiente checkpoint quizas haya que hacer un enviar_hndshake
    send(fd_kernel_memory, &tamanio_memoria, sizeof(int), 0);
    
    //para crear varios memory_stick
    char* ip_escucha = config_get_string_value(config, "IP_ESCUCHA");
    char* puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");

    int len_ip = strlen(ip_escucha) + 1;
    int len_puerto = strlen(puerto_escucha) + 1;

    send(fd_kernel_memory, &len_ip, sizeof(int), 0);
    send(fd_kernel_memory, ip_escucha, len_ip, 0);

    send(fd_kernel_memory, &len_puerto, sizeof(int), 0);
    send(fd_kernel_memory, puerto_escucha, len_puerto, 0);

    log_info(logger, "## Conectado a Kernel Memory");
    //log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio_memoria, ip_escucha, puerto_escucha);
    log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio_memoria);
}




