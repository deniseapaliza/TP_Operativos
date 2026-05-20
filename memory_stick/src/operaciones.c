#include "operaciones.h"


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

                if(direccion < 0 || /*direccion > tamanio_memoria ||*/ direccion + size > tamanio_memoria){
                    log_error(logger, "Lectura fuera de rango: dir=%d size=%d total=%d", direccion, size, tamanio_memoria);
                    
                    //op_code resp = RESP_ERROR;
                    //send(socket, &resp, sizeof(op_code), 0);
                    break;
                }

                pthread_mutex_lock(&mutex_memoria);
                send(socket, (char*)memoria + direccion, size, 0);
                pthread_mutex_unlock(&mutex_memoria);

                log_info(logger, "## Lectura de %d bytes", size);
                break;
            }

            case OP_ESCRITURA: {
                int direccion, size;

                if(recv(socket, &direccion, sizeof(int), MSG_WAITALL) <= 0) break;
                if(recv(socket, &size, sizeof(int), MSG_WAITALL) <= 0) break;

                void* buffer = malloc(size);
                if(buffer == NULL){
                    log_error(logger, "Error malloc escritura");
                    break;
                }
                if(recv(socket, buffer, size, MSG_WAITALL) <= 0){
                    free(buffer);
                    break;
                }

                usleep(memory_delay * 1000);

                if(direccion < 0 || direccion + size > tamanio_memoria){
                    log_error(logger, "Escritura fuera de rango: dir=%d size=%d total=%d", direccion, size, tamanio_memoria);
                    free(buffer);
                    op_code nok = -1;
                    send(socket, &nok, sizeof(op_code), 0);
                    break;
                }
                pthread_mutex_lock(&mutex_memoria);
                memcpy((char*)memoria + direccion, buffer, size);
                pthread_mutex_unlock(&mutex_memoria);

                free(buffer);

                op_code ok = OP_ESCRITURA;//Quizas RESP_OK // confirmación: devolvemos el mismo código
                send(socket, &ok, sizeof(op_code), 0);

                log_info(logger, "## Escritura de %d bytes", size);
                break;
            }
            default:
                log_warning(logger, "Operacion desconocida: %d", cod_op);
                break;
        }
    }
}