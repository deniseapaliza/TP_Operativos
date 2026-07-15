#include "kernel_scheduler.h"


int main(int argc, char* argv[]) {
    
    signal(SIGPIPE, SIG_IGN);
    
    // 1. Validaciones iniciales
    if (argc < 3) {
        printf("Uso: %s [CONFIG] [PATH_PROCESO]\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    // 2. Inicialización de módulos internos
    iniciar_configuracion(argv[1]);
    iniciar_logger();
    iniciar_planificador();
    iniciar_lista_mutexes();
    

    // 3. Conexiones iniciales 
    conectar_a_kernel_memory(); 

    //crear proceso inicial con prioridad máxima, CUALQUIER PROBLEMA COMENTAR!
    iniciar_nuevo_proceso(argv[2], 0);
    

    // 4. Puesta en marcha del servidor
    ejecutar_servidor_kernel(); 

    // 5. Cleanup 
    terminar_kernel();
    return EXIT_SUCCESS;
}

 
