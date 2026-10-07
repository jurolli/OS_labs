#include "division.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

void fail(const char *operation)
{
    perror(operation);
    exit(EXIT_FAILURE);
}

int open_input(void)
{
    char *path = NULL;
    size_t size = 0;
    fprintf(stderr, "[parent] PID=%d\nВведите имя файла:\n", getpid());
    if (getline(&path, &size, stdin) < 0) {
        free(path);
        if (!feof(stdin))
            fail("getline");
        fprintf(stderr, "Нет имени файла\n");
        exit(EXIT_FAILURE);
    }
    path[strcspn(path, "\r\n")] = '\0';
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        fail(path);
    free(path);
    return fd;
}

void run_child(const char *program, int input, int output)
{
    const char *slash = strrchr(program, '/');
    size_t prefix = slash ? (size_t)(slash - program + 1) : 0;
    char *path = malloc(prefix + sizeof("child"));
    if (!path)
        fail("malloc");
    memcpy(path, program, prefix);
    strcpy(path + prefix, "child");

    if (dup2(input, STDIN_FILENO) < 0 || dup2(output, STDOUT_FILENO) < 0)
        fail("dup2");
    if (close(input) < 0 || close(output) < 0)
        fail("close");
    execl(path, "child", (char *)NULL);
    fail("execl child");
}

int wait_child(pid_t pid)
{
    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR)
            fail("waitpid");
    }
    if (!WIFEXITED(status)) {
        fprintf(stderr, "Дочерний процесс прерван\n");
        return EXIT_FAILURE;
    }
    return WEXITSTATUS(status);
}

static int divide_line(char *line, int *result)
{
    int first = 1;
    char *p = line;
    while (*p) {
        while (isspace((unsigned char)*p))
            p++;
        if (!*p)
            break;

        char *end;
        errno = 0;
        long value = strtol(p, &end, 10);
        if (p == end || errno == ERANGE || value < INT_MIN || value > INT_MAX ||
            (*end && !isspace((unsigned char)*end))) {
            fprintf(stderr, "Ожидалось целое число типа int\n");
            return INVALID;
        }
        if (first) {
            *result = (int)value;
            first = 0;
        } else if (value == 0) {
            fprintf(stderr, "Деление на 0\n");
            return ZERO_DIVISOR;
        } else if (*result == INT_MIN && value == -1) {
            fprintf(stderr, "Переполнение int\n");
            return INVALID;
        } else {
            *result /= (int)value;
        }
        p = end;
    }
    return first ? DONE : RESULT;
}

int next_result(int *result)
{
    char *line = NULL;
    size_t capacity = 0;
    int status = DONE;
    while (getline(&line, &capacity, stdin) >= 0) {
        status = divide_line(line, result);
        if (status != DONE)
            break;
    }
    if (status == DONE && !feof(stdin)) {
        perror("getline");
        status = INVALID;
    }
    free(line);
    return status;
}
