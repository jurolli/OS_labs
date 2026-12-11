#include "network.h"

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

typedef struct Node {
    int id;
    pid_t pid;
    struct Node *next;
} Node;

enum { TIMEOUT = 1000, MAX_PENDING = 256 };

static Node root = {.id = -1};
static void *head;
static void *replies;
static const char *program;
static Message pending[MAX_PENDING];
static int count;
static unsigned long sequence;
static volatile sig_atomic_t quitting;

static void interrupt(int signal_number)
{
    (void)signal_number;
    quitting = 1;
}

static Node *find_node(int id)
{
    for (Node *node = &root; node; node = node->next)
        if (node->id == id)
            return node;
    return NULL;
}

static void reap(void)
{
    for (Node *node = root.next; node; node = node->next) {
        if (node->pid <= 0)
            continue;
        pid_t result = waitpid(node->pid, NULL, WNOHANG);
        if (result > 0)
            node->pid = 0;
        else if (result < 0 && errno != EINTR)
            perror("waitpid");
    }
}

static void destroy(Node *node)
{
    if (node->pid > 0) {
        if (kill(node->pid, SIGKILL) < 0 && errno != ESRCH)
            perror("kill");
        while (waitpid(node->pid, NULL, 0) < 0) {
            if (errno != EINTR) {
                perror("waitpid");
                break;
            }
        }
    }
    char path[100];
    snprintf(path, sizeof(path), "%s/%d", directory, node->id);
    if (unlink(path) < 0 && errno != ENOENT)
        perror("unlink");
    free(node);
}

static void print_reply(Message message)
{
    if (message.command == PING)
        printf("Ok: %d\n", !message.failed);
    else if (message.failed)
        printf("Error:%d: Node is unavailable\n", message.id);
    else if (message.command == TIME)
        printf("Ok:%d: %lld\n", message.id, (long long)message.value);
    else
        printf("Ok:%d\n", message.id);
}

static void expire(void)
{
    int64_t now = now_ms();
    for (int i = count - 1; i >= 0; i--) {
        if (pending[i].deadline > now)
            continue;
        Message request = pending[i];
        request.failed = 1;
        print_reply(request);
        pending[i] = pending[--count];
    }
}

static int poll_events(int read_input, int timeout, Message *response)
{
    zmq_pollitem_t items[] = {
        {replies, 0, ZMQ_POLLIN, 0},
        {NULL, STDIN_FILENO, ZMQ_POLLIN, 0}
    };
    int ready = zmq_poll(items, read_input ? 2 : 1, timeout);
    if (ready < 0) {
        if (errno != EINTR) {
            perror("zmq_poll");
            quitting = 1;
        }
        return 0;
    }
    if (items[0].revents & ZMQ_POLLIN) {
        Message answer;
        if (receive_message(replies, &answer) < 0)
            return 0;
        if (response && answer.number == response->number &&
            answer.id == response->id && answer.command == response->command) {
            *response = answer;
            return 1;
        }
        for (int i = 0; i < count; i++) {
            if (pending[i].number == answer.number) {
                print_reply(answer);
                pending[i] = pending[--count];
                break;
            }
        }
    }
    return items[1].revents != 0;
}

static int wait_reply(Message request)
{
    request.deadline = now_ms() + TIMEOUT;
    if (request.command != READY && send_message(head, &request) < 0)
        return 0;
    while (!quitting) {
        int remaining = request.deadline - now_ms();
        if (remaining <= 0)
            break;
        if (poll_events(0, remaining, &request))
            return !request.failed;
    }
    return 0;
}

static void drain(void)
{
    while (count && !quitting) {
        poll_events(0, 20, NULL);
        expire();
    }
}

static int connect_next(Node *parent, Node *next)
{
    int id = next ? next->id : -1;
    if (parent == &root) {
        void *socket = next ? open_queue(ZMQ_PUSH, id) : NULL;
        if (next && !socket)
            return 0;
        close_queue(head);
        head = socket;
    } else {
        Message link = {.number = ++sequence, .command = LINK, .id = parent->id, .next = id};
        if (!wait_reply(link))
            return 0;
    }
    parent->next = next;
    return 1;
}

static void create_node(int id, int parent_id)
{
    if (find_node(id)) {
        puts("Error: Already exists");
        return;
    }
    Node *parent = find_node(parent_id);
    if (!parent) {
        puts("Error: Parent not found");
        return;
    }
    drain();
    Node *node = calloc(1, sizeof(*node));
    if (!node) {
        perror("calloc");
        puts("Error: No memory");
        return;
    }
    node->id = id;
    node->next = parent->next;
    char current[24], next[24], owner[24];
    snprintf(current, sizeof(current), "%d", id);
    snprintf(next, sizeof(next), "%d", node->next ? node->next->id : -1);
    snprintf(owner, sizeof(owner), "%d", getpid());
    char *args[] = {(char *)program, "worker", current, next, owner, (char *)directory, NULL};
    int error = posix_spawnp(&node->pid, program, NULL, NULL, args, environ);
    if (error) {
        printf("Error: %s\n", strerror(error));
        free(node);
        return;
    }
    Message ready = {.command = READY, .id = id};
    if (!wait_reply(ready)) {
        puts("Error: Worker failed to start");
        destroy(node);
    } else if (!connect_next(parent, node)) {
        puts("Error: Parent is unavailable");
        destroy(node);
    } else {
        printf("Ok: %d\n", node->pid);
    }
}

static void remove_node(int id)
{
    Node *previous = &root;
    while (previous->next && previous->next->id != id)
        previous = previous->next;
    Node *node = previous->next;
    if (!node) {
        puts("Error: Not found");
        return;
    }
    drain();
    Message ping = {.number = ++sequence, .command = PING, .id = id};
    if (!wait_reply(ping) || !connect_next(previous, node->next)) {
        puts("Error: Node is unavailable");
        return;
    }
    destroy(node);
    puts("Ok");
}

static int parse_id(char *text, int *id)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno || *end || value < INT_MIN || value > INT_MAX)
        return 0;
    *id = (int)value;
    return 1;
}

static void handle(char *line)
{
    char cmd[16], target[32], argument[32], extra;
    int fields = sscanf(line, "%15s %31s %31s %c", cmd, target, argument, &extra);
    if (fields < 1)
        return;
    if (fields == 1 && !strcmp(cmd, "exit")) {
        drain();
        quitting = 1;
        return;
    }
    int id, parent = -1;
    if (fields < 2 || !parse_id(target, &id) || id == -1)
        goto invalid;
    if (!strcmp(cmd, "create") &&
        (fields == 2 || (fields == 3 && parse_id(argument, &parent)))) {
        create_node(id, parent);
        return;
    }
    if (!strcmp(cmd, "remove") && fields == 2) {
        remove_node(id);
        return;
    }

    Message request = {.number = ++sequence, .id = id};
    if (!strcmp(cmd, "ping") && fields == 2)
        request.command = PING;
    else if (!strcmp(cmd, "exec") && fields == 3) {
        if (!strcmp(argument, "start"))
            request.command = START;
        else if (!strcmp(argument, "stop"))
            request.command = STOP;
        else if (!strcmp(argument, "time"))
            request.command = TIME;
        else
            goto invalid;
    } else {
        goto invalid;
    }
    if (!find_node(id)) {
        if (request.command == PING)
            puts("Error: Not found");
        else
            printf("Error:%d: Not found\n", id);
        return;
    }
    request.deadline = now_ms() + TIMEOUT;
    if (send_message(head, &request) < 0) {
        request.failed = 1;
        print_reply(request);
    } else {
        pending[count++] = request;
    }
    return;

invalid:
    puts("Error: Invalid command");
}

static void controller(void)
{
    char line[256];
    size_t length = 0;
    while (!quitting) {
        reap();
        expire();
        if (!poll_events(count < MAX_PENDING, 50, NULL))
            continue;
        char c;
        ssize_t bytes = read(STDIN_FILENO, &c, 1);
        if (bytes < 0) {
            if (errno == EINTR)
                continue;
            perror("read");
            break;
        }
        if (!bytes || c == '\n') {
            if (length == sizeof(line)) {
                puts("Error: Command too long");
            } else {
                line[length] = 0;
                handle(line);
            }
            length = 0;
            if (!bytes) {
                drain();
                break;
            }
        } else if (length < sizeof(line)) {
            line[length++] = c;
        }
    }
}

int main(int argc, char **argv)
{
    program = argv[0];
    setbuf(stdout, NULL);
    context = zmq_ctx_new();
    if (!context) {
        perror("zmq_ctx_new");
        return 1;
    }
    int status = 1;
    char folder[] = "/tmp/os-labs-XXXXXX";
    if (argc == 6 && !strcmp(argv[1], "worker")) {
        directory = argv[5];
        status = worker(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
    } else if (argc == 1) {
        directory = mkdtemp(folder);
        if (!directory) {
            perror("mkdtemp");
        } else {
            replies = open_queue(ZMQ_PULL, -1);
            if (signal(SIGINT, interrupt) == SIG_ERR || signal(SIGTERM, interrupt) == SIG_ERR)
                perror("signal");
            else if (replies) {
                controller();
                status = 0;
            }
            close_queue(head);
            while (root.next) {
                Node *node = root.next;
                root.next = node->next;
                destroy(node);
            }
            close_queue(replies);
        }
    }
    if (zmq_ctx_term(context) < 0) {
        perror("zmq_ctx_term");
        return 1;
    }
    if (argc == 1 && directory) {
        char path[100];
        snprintf(path, sizeof(path), "%s/-1", directory);
        if (unlink(path) < 0 && errno != ENOENT)
            perror("unlink");
        if (rmdir(directory) < 0)
            perror("rmdir");
    }
    return status;
}
