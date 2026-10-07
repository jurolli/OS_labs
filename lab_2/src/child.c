#include "division.h"

#include <stdio.h>
#include <unistd.h>

int main(void)
{
    fprintf(stderr, "[child] PID=%d\n", getpid());
    int value, status;
    while ((status = next_result(&value)) == RESULT) {
        if (printf("%d\n", value) < 0)
            fail("printf");
    }
    if (fflush(stdout) != 0)
        fail("fflush");
    return status;
}
