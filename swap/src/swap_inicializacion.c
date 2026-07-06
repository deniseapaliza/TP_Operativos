#include "swap_inicializacion.h"



void inicializar_swap_file() {

    swap_file = NULL;
    swap_file = fopen(SWAP_FILE_PATH, "wb+");
    if (swap_file == NULL) {
        log_error(logger, "No se pudo crear el swap_file");
        //return;
        exit(EXIT_FAILURE);
    }


    fseek(swap_file, SWAP_FILE_SIZE - 1, SEEK_SET);
    char cero = 0;
    fwrite(&cero, sizeof(char), 1, swap_file);
    log_info(logger, "swap_file %s  inicializado exitosamente con %d bytes", SWAP_FILE_PATH, SWAP_FILE_SIZE);
}


void cleanup() {
    close(fd_kernel_memory);
    fclose(swap_file);
    config_destroy(config);
    log_destroy(logger);
}


