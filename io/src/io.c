#include "io.h"

t_log* logger;
t_config* config;
int fd_scheduler;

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

	char* tipo = argv[2];	//TIPOS ADMISIBLES: SLEEP, STDIN, STDOUT

    // 🔴 Logger desde config
    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

	logger = log_create("io.log", "IO", 1, log_level);

	//primero conectamos con el kernel scheduler
	conectar_a_scheduler();
	log_info(logger, "IO  lista para recibir procesos");



	while(1) {
    // PRIMERO recibe el PID del proceso 
    int pid;
    if(recv(fd_scheduler, &pid, sizeof(int), MSG_WAITALL) <= 0){
        log_error(logger, "Se desconectó el Kernel Scheduler");
        break;
    }

    log_info(logger, "## PID: %d - Inicio de IO", pid);

    // recibir tipo de operacion
    int op;
    if (recv(fd_scheduler, &op, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(logger, "Error recibiendo operación");
        break;
    }
    // Validación de tipo de interfaz
    if (
        (strcmp(tipo, "SLEEP") == 0 && op != OP_IO_SLEEP) ||
        (strcmp(tipo, "STDIN") == 0 && op != OP_IO_STDIN) ||
        (strcmp(tipo, "STDOUT") == 0 && op != OP_IO_STDOUT)
    ) {
        log_error(logger, "Operacion no valida para esta interfaz");
        continue;
    }

    switch(op) {  // ESTOS CASE NO SEE PUDIEERON PROBAR TODAVIA
        case OP_IO_SLEEP: {
            int tiempo_ms;

            if (recv(fd_scheduler, &tiempo_ms, sizeof(int), MSG_WAITALL) <= 0) {
                log_error(logger, "Error recibiendo tiempo de sleep");
                break;
            }
            log_info(logger, "## PID: %d - Haciendo sleep por %d milisegundos.", pid, tiempo_ms);
            
            usleep(tiempo_ms * 1000); // es como un sleep pero multiplicado por 1000 te cuenta en milisegundos
            
            //send(fd_scheduler, &pid, sizeof(int), 0); esto se tiene que poner para que reciba el scheduler que pid desbloquear
            int ok = 1; 
            send(fd_scheduler, &ok, sizeof(int), 0); // estos dos send los tiene que recibir el scheduler en el case mod_io
            break;
        }
        
        case OP_IO_STDIN: {
            int cantidad;

            if (recv(fd_scheduler, &cantidad, sizeof(int), MSG_WAITALL) <= 0) { // recibe la cantidad de bytes que va a leer
                log_error(logger, "Error recibiendo cantidad de bytes a leer");
                break;
            }

            log_info(logger, "## PID: %d - Ingrese %d caracteres:", pid, cantidad);
            
            char* buffer = calloc(cantidad + 1, sizeof(char)); // calloc inicializa todo en 0 automaticamente, por si el usuario escribe menos caracteres que los pedidos
            char input[256]; // 256 limite 

            fgets(input, 256, stdin);
            int len = strlen(input);
            if(len > 0 && input[len-1] == '\n') // input = "hola\n" queda hola osea esto sirve para que termine con el enter
                input[len-1] = '\0';
            strncpy(buffer, input, cantidad);
            
             // mandamos lo leido al scheduler para que lo escriba en memoria
            send(fd_scheduler, buffer, cantidad, 0);

            int ok = 1; 
            send(fd_scheduler, &ok, sizeof(int), 0); 

            free(buffer);
            break;
        }
        case OP_IO_STDOUT: {
            int size;

            if (recv(fd_scheduler, &size, sizeof(int), MSG_WAITALL) <= 0) { // recibe el tamaño del contenido que hay que imprimir
                log_error(logger, "Error recibiendo tamaño STDOUT");
                break;
            }
            
            char* contenido = malloc(size + 1);
            
            // recibimos el contenido a imprimir
            if (recv(fd_scheduler, contenido, size, MSG_WAITALL) <= 0) {
                log_error(logger, "Error recibiendo contenido STDOUT");
                free(contenido);
                break;
            }
            log_info(logger, "## PID: %d - %.*s", pid, size, contenido);
            printf("%s\n", contenido);  // lo imprimimos por pantalla
            
            // avisamos al scheduler que terminamos de imprimir
            int ok = 1;
            send(fd_scheduler, &ok, sizeof(int), 0);

            free(contenido);
            break;
        }
        */
        default:
            log_warning(logger, "Operacion desconocida.");
            break;
    }

    log_info(logger, "## PID: %d - Fin de IO", pid);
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

	log_info(logger, "## Conectado a Kernel Scheduler");


}

