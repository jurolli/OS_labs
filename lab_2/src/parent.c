#include "division.h"

#include <errno.h>
#include <stdio.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    (void)argc;
    int input = open_input();
    int channel[2];
    if (pipe(channel) < 0)
        fail("pipe");

    pid_t pid = fork();
    if (pid < 0)
        fail("fork");
    if (pid == 0) {
        if (close(channel[0]) < 0)
            fail("close");
        run_child(argv[0], input, channel[1]);
    }

    int error = 0;
    if (close(channel[1]) < 0) {
        perror("close pipe");
        error = 1;
    }
    if (close(input) < 0) {
        perror("close input");
        error = 1;
    }
    char buffer[4096];
    while (!error) {
        ssize_t count = read(channel[0], buffer, sizeof(buffer));
        if (count < 0 && errno == EINTR)
            continue;
        if (count == 0)
            break;
        if (count < 0 || fwrite(buffer, 1, count, stdout) != (size_t)count) {
            perror("pipe/output");
            error = 1;
        }
    }
    if (close(channel[0]) < 0 || fflush(stdout) != 0) {
        perror("close/output");
        error = 1;
    }
    int status = wait_child(pid);
    return error || status != 0;
}
