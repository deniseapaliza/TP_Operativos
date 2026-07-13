#include "io.h"

t_log* logger;
t_config* config;
int fd_scheduler;
char* tipo_io; // variable global para acceder al tipo desde conectar_a_scheduler

int main(int argc, char* argv[]) {
    // Validación argumentos (TP obligatorio)
    if (argc < 3 ) {
        printf("Uso: %s [CONFIG] [TIPO_IO]\n", argv[0]); 
        return EXIT_FAILURE;
    }

    config = config_create(argv[1]);
    if(config == NULL){
        printf("Error: no se pudo cargar el config\n");
        return EXIT_FAILURE;
    }

    tipo_io = argv[2];	//TIPOS ADMISIBLES: SLEEP, STDIN, STDOUT


    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

	char nombre_log[64];
    snprintf(nombre_log, sizeof(nombre_log), "io_%s.log", tipo_io);

    logger = log_create(nombre_log, tipo_io, true, log_level);

	//primero conectamos con el kernel scheduler
	conectar_a_scheduler();
	log_info(logger, "IO  lista para recibir procesos");

	while(1) {
        // recibimos el codigo de operacion del paquete
        // recibir_operacion lee el primer int del socket que es el codigo_operacion
        int cod_op = recibir_operacion(fd_scheduler);
        if(cod_op == -1) {
            log_error(logger, "Se desconectó el Kernel Scheduler");
            break;
        }

        // recibimos el contenido del paquete (pid + parametros)
        t_list* datos = recibir_paquete(fd_scheduler);

        switch(cod_op) {  
            case PETICION_IO_SLEEP: {
                log_debug(logger, "DEBUG: Llegó PETICION_IO_SLEEP. Tamaño de lista: %d", list_size(datos));
                // datos[0] = pid, datos[1] = tiempo_ms

                if (list_size(datos) < 2) {
                    log_error(logger, "ERROR: La lista no tiene los elementos suficientes!");
                    break;
                }
                
                int pid       = *(int*) list_get(datos, 0);
                int tiempo_ms = *(int*) list_get(datos, 1);

                log_info(logger, "## PID: %d - Inicio de IO", pid);
                log_info(logger, "## PID: %d - Haciendo sleep por %d milisegundos.", pid, tiempo_ms);
                
                usleep(tiempo_ms * 1000); // es como un sleep pero multiplicado por 1000 te cuenta en milisegundos
                
                // avisamos que terminamos mandando el pid para que el scheduler sepa qué proceso desbloquear
                t_paquete* respuesta = crear_paquete(FIN_IO);
                agregar_a_paquete(respuesta, &pid, sizeof(int));
                enviar_paquete(respuesta, fd_scheduler);
                eliminar_paquete(respuesta);

                log_info(logger, "## PID: %d - Fin de IO", pid);
                break;
            }
            
            case PETICION_IO_STDIN: {
                // datos[0] = pid, datos[1] = cantidad de bytes a leer
                int pid = *(int*) list_get(datos, 0);
                int cantidad = *(int*) list_get(datos, 1);
    
                log_info(logger, "## PID: %d - Inicio de IO", pid);
                log_info(logger, "## PID: %d - Ingrese %d caracteres:", pid, cantidad);
                
                char* buffer = calloc(cantidad + 1, sizeof(char));
                char* input  = calloc(cantidad + 2, sizeof(char)); // +1 para '\n' que puede dejar fgets, +1 para '\0'

                if (fgets(input, cantidad + 2, stdin) == NULL) {
                    log_warning(logger, "## PID: %d - No se pudo leer entrada (EOF o error de stdin)", pid);
                } else {
                    int len = strlen(input);
                    if (len > 0 && input[len-1] == '\n')
                        input[len-1] = '\0';
                    strncpy(buffer, input, cantidad);
                }
                free(input);
                /*if(len > 0 && input[len-1] == '\n') // input = "hola\n" queda hola osea esto sirve para que termine con el enter
                    input[len-1] = '\0';*/
                //strncpy(buffer, input, cantidad);
                
                // mandamos lo leido al scheduler para que lo escriba en memoria
                // incluimos el pid para que el scheduler sepa a qué proceso corresponde
                t_paquete* respuesta = crear_paquete(FIN_IO);
                agregar_a_paquete(respuesta, &pid, sizeof(int));
                agregar_a_paquete(respuesta, buffer, cantidad);
                enviar_paquete(respuesta, fd_scheduler);
                eliminar_paquete(respuesta);

                free(buffer);
                log_info(logger, "## PID: %d - Fin de IO", pid);
                break;
            }

            case PETICION_IO_STDOUT: {
                // datos[0] = pid, datos[1] = tamanio, datos[2] = contenido a imprimir
                int pid = *(int*) list_get(datos, 0);
                int tamanio = *(int*) list_get(datos, 1);
                char* contenido = (char*) list_get(datos, 2);

                log_info(logger, "## PID: %d - Inicio de IO", pid);
                log_info(logger, "## PID: %d - %.*s", pid, tamanio, contenido); // log obligatorio
                printf("%.*s\n", tamanio, contenido);  // lo imprimimos por pantalla
                
                // avisamos al scheduler que terminamos de imprimir
                t_paquete* respuesta = crear_paquete(FIN_IO);
                agregar_a_paquete(respuesta, &pid, sizeof(int));
                enviar_paquete(respuesta, fd_scheduler);
                eliminar_paquete(respuesta);

                log_info(logger, "## PID: %d - Fin de IO", pid);
                break;
            }
            
            default:
                log_warning(logger, "Operacion desconocida.");
                break;
        }

        // liberamos la lista de datos del paquete
        list_destroy_and_destroy_elements(datos, free);
    }
	
    // CLEANUP
    config_destroy(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}

void conectar_a_scheduler(){

	char* ip = config_get_string_value(config, "IP_SCHEDULER");
	char* puerto = config_get_string_value(config, "PUERTO_SCHEDULER");
	
	fd_scheduler = crear_conexion(ip, puerto);
	if(fd_scheduler == -1){
		log_error(logger, "Error al conectar con Kernel Scheduler");
		exit(EXIT_FAILURE);
	}
	
	t_modulo mi_identidad = MOD_IO;
	
    send(fd_scheduler, &mi_identidad, sizeof(t_modulo), 0);

    // mandamos el nombre (SLEEP, STDIN, STDOUT) para que el Scheduler sepa qué tipo somos
    int len = strlen(tipo_io) + 1;
    send(fd_scheduler, &len, sizeof(int), 0);
    send(fd_scheduler, tipo_io, len, 0);

	log_info(logger, "## Conectado a Kernel Scheduler");


}

