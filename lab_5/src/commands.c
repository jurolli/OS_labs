#include "commands.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char spaces[] = " \t\r\n";

static int integral_command(Functions functions)
{
    float args[3];
    for (int i = 0; i < 3; i++) {
        char *token = strtok(NULL, spaces);
        if (!token)
            return -1;
        char *end;
        errno = 0;
        args[i] = strtof(token, &end);
        if (errno || *end || !isfinite(args[i]))
            return -1;
    }
    if (strtok(NULL, spaces) || args[2] <= 0)
        return -1;
    float result = functions.integral(args[0], args[1], args[2]);
    if (!isfinite(result))
        return -1;
    printf("%.6f\n", result);
    return 0;
}

static int sort_command(Functions functions, int *array)
{
    int count = 0;
    char *token;
    while ((token = strtok(NULL, spaces))) {
        char *end;
        errno = 0;
        long value = strtol(token, &end, 10);
        if (errno || *end || value < INT_MIN || value > INT_MAX || count == INT_MAX - 1)
            return -1;
        array[++count] = (int)value;
    }
    if (!count)
        return -1;
    array[0] = count;
    int *sorted = functions.sort(array);
    for (int i = 1; i <= count; i++)
        printf("%d%c", sorted[i], i == count ? '\n' : ' ');
    return 0;
}

int read_commands(Functions functions)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    while ((length = getline(&line, &capacity, stdin)) >= 0) {
        char *command = strtok(line, spaces);
        if (!command)
            continue;
        if (!strcmp(command, "0") && !strtok(NULL, spaces)) {
            free(line);
            return 1;
        }
        int status = -1;
        if (!strcmp(command, "1")) {
            status = integral_command(functions);
        } else if (!strcmp(command, "2")) {
            int *array = calloc(length, sizeof(int));
            if (!array) {
                perror("calloc");
                free(line);
                return -1;
            }
            status = sort_command(functions, array);
            free(array);
        }
        if (status < 0)
            fprintf(stderr, "Формат: 1 A B шаг (шаг > 0) или 2 число число ...\n");
        if (fflush(stdout) != 0 || ferror(stdout)) {
            perror("stdout");
            free(line);
            return -1;
        }
    }
    free(line);
    if (!feof(stdin)) {
        perror("getline");
        return -1;
    }
    return 0;
}
