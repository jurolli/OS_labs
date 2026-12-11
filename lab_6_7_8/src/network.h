#ifndef NETWORK_H
#define NETWORK_H

#include <stdint.h>
#include <sys/types.h>
#include <zmq.h>

enum Command { READY, LINK, START, STOP, TIME, PING };

typedef struct {
    unsigned long number;
    enum Command command;
    int id;
    int next;
    int failed;
    int64_t deadline;
    int64_t value;
} Message;

extern void *context;
extern const char *directory;

int64_t now_ms(void);
void *open_queue(int type, int id);
void close_queue(void *socket);
int send_message(void *socket, const Message *message);
int receive_message(void *socket, Message *message);
int worker(int id, int next, pid_t owner);

#endif
