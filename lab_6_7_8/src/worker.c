#include "network.h"

#include <errno.h>
#include <stdio.h>
#include <unistd.h>

typedef struct {
    int running;
    int64_t started;
    int64_t elapsed;
} Timer;

static int64_t update_timer(Timer *timer, enum Command command)
{
    int64_t now = now_ms();
    if (command == START && !timer->running) {
        timer->started = now;
        timer->running = 1;
    }
    if (command == STOP && timer->running) {
        timer->elapsed += now - timer->started;
        timer->running = 0;
    }
    if (timer->running)
        return timer->elapsed + now - timer->started;
    return timer->elapsed;
}

int worker(int id, int next, pid_t owner)
{
    void *inbox = open_queue(ZMQ_PULL, id);
    void *reply = open_queue(ZMQ_PUSH, -1);
    void *forward = next == -1 ? NULL : open_queue(ZMQ_PUSH, next);
    Timer timer = {0};
    Message message = {.command = READY, .id = id};
    if (!inbox || !reply || (next != -1 && !forward) || send_message(reply, &message) < 0)
        goto cleanup;

    while (getppid() == owner) {
        zmq_pollitem_t item = {inbox, 0, ZMQ_POLLIN, 0};
        int ready = zmq_poll(&item, 1, 250);
        if (ready < 0 && errno != EINTR) {
            perror("zmq_poll");
            break;
        }
        if (ready <= 0)
            continue;
        if (receive_message(inbox, &message) < 0)
            break;
        if (now_ms() >= message.deadline)
            continue;

        if (message.id != id) {
            if (send_message(forward, &message) == 0)
                continue;
            message.failed = 1;
        } else if (message.command == LINK) {
            void *target = NULL;
            if (message.next != -1)
                target = open_queue(ZMQ_PUSH, message.next);
            if (message.next != -1 && !target) {
                message.failed = 1;
            } else {
                close_queue(forward);
                forward = target;
            }
        } else if (message.command != PING) {
            message.value = update_timer(&timer, message.command);
        }
        if (send_message(reply, &message) < 0)
            break;
    }

cleanup:
    close_queue(forward);
    close_queue(reply);
    close_queue(inbox);
    return 0;
}
