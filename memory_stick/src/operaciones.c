#include "operaciones.h"


void atender_operaciones(int socket){

    while (1) {
        
        op_code cod_op = recibir_operacion(socket);

        if(cod_op == -1){
            log_warning(logger, "Cliente desconectado");
            break;
        }

        switch (cod_op) {

            case OP_LECTURA: {

                t_list* paquete = recibir_paquete(socket);
                int direccion = *(int*) list_get(paquete, 0);
                int size = *(int*) list_get(paquete, 1);
                list_destroy_and_destroy_elements(paquete, free);
                
                //int direccion, size;

                //if(recv(socket, &direccion, sizeof(int), MSG_WAITALL) <= 0) break;
                //if(recv(socket, &size, sizeof(int), MSG_WAITALL) <= 0) break;

                if(direccion < 0 || size <= 0 || direccion >= tamanio_memoria || size > tamanio_memoria - direccion){
                    log_error(logger, "Lectura fuera de rango: dir=%d size=%d total=%d", direccion, size, tamanio_memoria);
                    //op_code resp = RESP_ERROR;
                    //send(socket, &resp, sizeof(op_code), 0);
                    break;
                }

                usleep(memory_delay * 1000);
                
                t_paquete* resp = crear_paquete(RESPUESTA_DE_LECTURA);

                pthread_mutex_lock(&mutex_memoria);
                //send(socket, (char*)memoria + direccion, size, 0);
                agregar_a_paquete(resp, (char*)memoria + direccion, size);
                pthread_mutex_unlock(&mutex_memoria);

                enviar_paquete(resp, socket);
                eliminar_paquete(resp);

                log_info(logger, "## Lectura de %d bytes", size);
                break;
            }

            case OP_ESCRITURA: {
                /*int direccion, size;

                if(recv(socket, &direccion, sizeof(int), MSG_WAITALL) <= 0) break;
                if(recv(socket, &size, sizeof(int), MSG_WAITALL) <= 0) break;
                */

                t_list* paquete = recibir_paquete(socket);
                int direccion = *(int*) list_get(paquete, 0);
                int size = *(int*) list_get(paquete, 1);
                void* buffer = list_get(paquete, 2);
                
                if(direccion < 0 || size <= 0 || direccion >= tamanio_memoria || size > tamanio_memoria - direccion){
                    log_error(logger, "Escritura fuera de rango: dir=%d size=%d total=%d", direccion, size, tamanio_memoria);
                    //op_code resp = RESP_ERROR;
                    //send(socket, &resp, sizeof(op_code), 0);
                    list_destroy_and_destroy_elements(paquete, free);
                    break;
                }

                /*
                buffer = malloc(size);
                if(buffer == NULL){
                    log_error(logger, "Error malloc escritura");
                    break;
                }
                if(recv(socket, buffer, size, MSG_WAITALL) <= 0){
                    free(buffer);
                    break;
                }
                */

                usleep(memory_delay * 1000);

                pthread_mutex_lock(&mutex_memoria);
                memcpy((char*)memoria + direccion, buffer, size);
                pthread_mutex_unlock(&mutex_memoria);

                list_destroy_and_destroy_elements(paquete, free);

                /*
                op_code resp = RESP_OK;
                send(socket, &resp, sizeof(op_code), 0);
                */
                t_paquete* resp = crear_paquete(RESPUESTA_DE_ESCRITURA);
                enviar_paquete(resp, socket);
                eliminar_paquete(resp);


                log_info(logger, "## Escritura de %d bytes", size);
                break;
            }
            default:
                log_warning(logger, "Operacion desconocida: %d", cod_op);
                break;
        }
    }
}


