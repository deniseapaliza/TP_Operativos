#include "operaciones.h"

#define OP_LECTURA 1
#define OP_ESCRITURA 2

void atender_operaciones(int socket){

    while (1) {
        int cod_op;

        if(recv(socket, &cod_op, sizeof(int), MSG_WAITALL) <= 0){
            log_warning(logger, "Cliente desconectado");
            break;
        }

        switch (cod_op) {

            case OP_LECTURA: {
                int direccion, size;

                if(recv(socket, &direccion, sizeof(int), MSG_WAITALL) <= 0) break;
                if(recv(socket, &size, sizeof(int), MSG_WAITALL) <= 0) break;

                usleep(memory_delay * 1000);

                if(direccion < 0 || direccion + size > tamanio_memoria){
                    log_error(logger, "Lectura fuera de rango");
                    break;
                }

                send(socket, (char*)memoria + direccion, size, 0);

                log_info(logger, "## Lectura de %d bytes", size);
                break;
            }

            case OP_ESCRITURA: {
                int direccion, size;

                if(recv(socket, &direccion, sizeof(int), MSG_WAITALL) <= 0) break;
                if(recv(socket, &size, sizeof(int), MSG_WAITALL) <= 0) break;

                void* buffer = malloc(size);
                if(buffer == NULL){
                    log_error(logger, "Error malloc");
                    break;
                }
                if(recv(socket, buffer, size, MSG_WAITALL) <= 0){
                    free(buffer);
                    break;
                }

                usleep(memory_delay * 1000);

                if(direccion < 0 || direccion + size > tamanio_memoria){
                    log_error(logger, "Escritura fuera de rango");
                    free(buffer);
                    break;
                }

                memcpy((char*)memoria + direccion, buffer, size);

                int ok = 1;
                send(socket, &ok, sizeof(int), 0);

                log_info(logger, "## Escritura de %d bytes", size);

                free(buffer);
                break;
            }
            default:
                log_warning(logger, "Operacion desconocida");
                break;
        }
    }
}