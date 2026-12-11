#include "network.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

void *context;
const char *directory;

int64_t now_ms(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) < 0) {
        perror("clock_gettime");
        exit(1);
    }
    return (int64_t)time.tv_sec * 1000 + time.tv_nsec / 1000000;
}

void close_queue(void *socket)
{
    if (socket && zmq_close(socket) < 0)
        perror("zmq_close");
}

void *open_queue(int type, int id)
{
    char address[100];
    int length = snprintf(address, sizeof(address), "ipc://%s/%d", directory, id);
    if (length < 0 || (size_t)length >= sizeof(address))
        return NULL;

    void *socket = zmq_socket(context, type);
    if (!socket) {
        perror("zmq_socket");
        return NULL;
    }
    int zero = 0;
    if (zmq_setsockopt(socket, ZMQ_LINGER, &zero, sizeof(zero)) < 0 ||
        (type == ZMQ_PULL ? zmq_bind(socket, address) : zmq_connect(socket, address)) < 0) {
        perror("ZeroMQ");
        close_queue(socket);
        return NULL;
    }
    return socket;
}

int send_message(void *socket, const Message *message)
{
    if (!socket)
        return -1;
    int result;
    do {
        result = zmq_send(socket, message, sizeof(*message), ZMQ_DONTWAIT);
    } while (result < 0 && errno == EINTR);
    if (result < 0)
        perror("zmq_send");
    return result < 0 ? -1 : 0;
}

int receive_message(void *socket, Message *message)
{
    int size;
    do {
        size = zmq_recv(socket, message, sizeof(*message), 0);
    } while (size < 0 && errno == EINTR);
    if (size != sizeof(*message)) {
        fprintf(stderr, "Ошибка приёма сообщения\n");
        return -1;
    }
    return 0;
}
