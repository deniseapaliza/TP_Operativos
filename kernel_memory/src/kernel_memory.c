#include "kernel_memory.h"


int main(int argc, char* argv[]) {

    signal(SIGPIPE, SIG_IGN);
    // 1. Validaciones iniciales
    if (argc < 2) {
        printf("Uso: %s [CONFIG]\n", argv[0]);
        return EXIT_FAILURE;
    }

    // 2. Inicialización de recursos básicos
    iniciar_configuracion_memory(argv[1]);
    iniciar_logger_memory();

    // 3. Preparación del Espacio de Usuario 
    iniciar_estructuras_memoria();

    // 4. Puesta en marcha del servidor
    ejecutar_servidor_memory();

    // 5. Cleanup
    terminar_memory();
    return EXIT_SUCCESS;
}

