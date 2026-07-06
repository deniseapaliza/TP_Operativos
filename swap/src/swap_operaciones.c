#include "swap_operaciones.h"



void atender_al_memory(int socket) {
    while(1){
          op_code codigo = recibir_operacion(socket);

        if (codigo == -1){
            log_warning(logger, "El cliente %d se desconectó.", socket);
            break;
        }

        switch(codigo) {
            case ESCRITURA_SWAP: {
                int num_bloque = recibir_entero(socket);
                void* contenido = malloc(BLOCK_SIZE);
                recv(socket, contenido, BLOCK_SIZE, MSG_WAITALL);

                escribir_swap(socket, num_bloque, contenido);
                free(contenido);
                break;
            }
            case LECTURA_SWAP: {
                int num_bloque = recibir_entero(socket);
                leer_swap(socket, num_bloque);
                break; 
            }
            default: {
                log_error(logger, "Operación desconocida");
                break;
            }
        }
    }
}

/*
FILE *swap_file;
swap_file=fopen("swap_file.bin","wb+");

tipo aux;

fwrite(&aux, sizeof(tipo), 1, swap_file);

while(!feof(swap_file)){

}

fclose(swap_file);
*/

/*escribir_swap: recibe número de bloque y su contenido. devuelve un op_code escritura_exitosa al
memory.  “## Escritura del bloque: <NUMERO_BLOQUE>”*/

/*
Para esta operación se recibirá el número de bloque a escribir y su contenido asociado.
Como resultado de esta operación se deberá devolver una confirmación al Kernel Memory de que la escritura fue exitosa.

*/


void escribir_swap(int socket, int num_bloque, void* contenido) {
    int numero_bytes = num_bloque*BLOCK_SIZE;//al fianl lo decalramos como variable glbal tambien

    fseek(swap_file, numero_bytes,SEEK_SET);
    fwrite(contenido, BLOCK_SIZE, 1, swap_file);
    fflush(swap_file);//buscamos y supuestmente vacia el buffer. lo ponemos poe las dudas



    op_code codigo = ESCRITURA_EXITOSA;
    send(socket, &codigo, sizeof(op_code), 0);
    log_info(logger, "## Escritura del bloque: %d", num_bloque);
    
}



void leer_swap(int socket, int num_bloque) {
    int numero_bytes = num_bloque * BLOCK_SIZE;
    fseek(swap_file, numero_bytes, SEEK_SET);

    void* contenido = malloc(BLOCK_SIZE);
    fread(contenido, BLOCK_SIZE, 1, swap_file);

    op_code codigo = LECTURA_EXITOSA; 
    send(socket, &codigo, sizeof(op_code), 0);

    send(socket, contenido, BLOCK_SIZE, 0);

    log_info(logger, "## Lectura del bloque: %d", num_bloque);

    free(contenido);
}





