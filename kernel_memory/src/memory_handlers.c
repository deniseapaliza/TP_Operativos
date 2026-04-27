/*#include "handlers.h"

int recibir_handshake(int socket){
    int modulo;
    if(recv(socket, &modulo, sizeof(int), MSG_WAITALL) <= 0)
        return -1;
    return modulo;
}

void manejar_handshake(int socket, int modulo){

    switch(modulo){

        case MOD_CPU:
            manejar_cpu(socket);
            break;

        case MOD_KERNEL:
            log_info(logger, "## Kernel Scheduler Conectado - FD: %d", socket);
            break;

        case MOD_MEMORY_STICK:
            manejar_memory_stick(socket);
            break;

        case MOD_SWAP:
            log_info(logger, "## SWAP Conectado");
            break;

        default:
            log_warning(logger, "Modulo desconocido");
            break;
    }
}

void manejar_cpu(int socket){

    int id_cpu;
    recv(socket, &id_cpu, sizeof(int), MSG_WAITALL);

    log_info(logger, "## CPU %d Conectada", id_cpu);

    pthread_mutex_lock(&mutex_sticks);

    int cant = list_size(lista_sticks_disponibles);
    send(socket, &cant, sizeof(int), 0);

    for(int i=0;i<cant;i++){
        t_info_stick* s = list_get(lista_sticks_disponibles, i);

        int l1 = strlen(s->ip)+1;
        int l2 = strlen(s->puerto)+1;

        send(socket,&l1,sizeof(int),0);
        send(socket,s->ip,l1,0);

        send(socket,&l2,sizeof(int),0);
        send(socket,s->puerto,l2,0);
    }

    pthread_mutex_unlock(&mutex_sticks);
}

void manejar_memory_stick(int socket){

    int tamanio;
    recv(socket,&tamanio,sizeof(int),MSG_WAITALL);

    int len_ip;
    recv(socket,&len_ip,sizeof(int),MSG_WAITALL);
    char* ip = malloc(len_ip);
    recv(socket,ip,len_ip,MSG_WAITALL);

    int len_puerto;
    recv(socket,&len_puerto,sizeof(int),MSG_WAITALL);
    char* puerto = malloc(len_puerto);
    recv(socket,puerto,len_puerto,MSG_WAITALL);

    t_info_stick* info = malloc(sizeof(t_info_stick));
    info->ip = ip;
    info->puerto = puerto;

    pthread_mutex_lock(&mutex_sticks);
    list_add(lista_sticks_disponibles, info);
    pthread_mutex_unlock(&mutex_sticks);

    log_info(logger, "## Memory Stick de %d bytes Conectada (%s:%s)", tamanio, ip, puerto);
}*/