#include "operaciones.h"

#define OP_LECTURA 1
#define OP_ESCRITURA 2

void atender_operaciones(int socket){

    while (1) {
        int cod_op;

        if(recv(socket, &cod_op, sizeof(int), MSG_WAITALL) <= 0){
            log_warning(logger, "CPU desconectada");
            break;
        }

        switch (cod_op) {

            case OP_LECTURA: {
                int direccion, size;

                recv(socket, &direccion, sizeof(int), MSG_WAITALL);
                recv(socket, &size, sizeof(int), MSG_WAITALL);

                usleep(memory_delay * 1000);

                if(direccion + size > tamanio_memoria){
                    log_error(logger, "Lectura fuera de rango");
                    break;
                }

                send(socket, memoria + direccion, size, 0);

                log_info(logger, "## Lectura de %d bytes", size);
                break;
            }

            case OP_ESCRITURA: {
                int direccion, size;

                recv(socket, &direccion, sizeof(int), MSG_WAITALL);
                recv(socket, &size, sizeof(int), MSG_WAITALL);

                void* buffer = malloc(size);
                recv(socket, buffer, size, MSG_WAITALL);

                usleep(memory_delay * 1000);

                if(direccion + size > tamanio_memoria){
                    log_error(logger, "Escritura fuera de rango");
                    free(buffer);
                    break;
                }

                memcpy(memoria + direccion, buffer, size);

                int ok = 1;
                send(socket, &ok, sizeof(int), 0);

                log_info(logger, "## Escritura de %d bytes", size);

                free(buffer);
                break;
            }
        }
    }
}