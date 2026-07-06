#include "swap_conexiones.h"



void conectar_a_kernel_memory(){

	char *ip = config_get_string_value(config, "IP_KERNEL_MEMORY");
	char *puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");

	fd_kernel_memory = crear_conexion(ip, puerto);
	if(fd_kernel_memory == -1){
		log_error(logger, "Error al conectar con Kernel Memory");
		exit(EXIT_FAILURE);
	}
	//LE DECIMOS QUE SOMOS EL CIENTE SWAP AL SERVIDOR
	t_modulo mi_identidad = MOD_SWAP;

	send(fd_kernel_memory, &mi_identidad, sizeof(t_modulo), 0);
    log_info(logger, "Conectado a Kernel memory");

	pasarle_tamanios_al_memory();
	return;
}

void pasarle_tamanios_al_memory(){
    send(fd_kernel_memory, &BLOCK_SIZE, sizeof(int), 0);
    send(fd_kernel_memory, &SWAP_FILE_SIZE, sizeof(int), 0);
    log_info(logger, "Tamaños de bloques y archivo swap_file enviados al memory.");
	return;
}


