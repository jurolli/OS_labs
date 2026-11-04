#include "division.h"
#include "shared.h"

#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    (void)argc;
    int input = open_input();
    struct stat info;
    if (fstat(input, &info) < 0)
        fail("fstat");
    if (!S_ISREG(info.st_mode) ||
        (uintmax_t)info.st_size > (INT64_MAX - sizeof(Shared)) / sizeof(int)) {
        fprintf(stderr, "Нужен обычный файл допустимого размера\n");
        return 1;
    }
    size_t size = sizeof(Shared) + (size_t)info.st_size * sizeof(int);
    FILE *file = tmpfile();
    if (!file)
        fail("tmpfile");
    int fd = fileno(file);
    if (fd < 0 || ftruncate(fd, size) < 0)
        fail("fileno/ftruncate");
    Shared *data = mmap(NULL, size, PROT_READ, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED)
        fail("mmap");

    pid_t pid = fork();
    if (pid < 0)
        fail("fork");
    if (pid == 0)
        run_child(argv[0], input, fd);

    int status = wait_child(pid);
    if (close(input) < 0 || fclose(file) != 0)
        fail("close");
    for (size_t i = 0; i < data->count; i++) {
        if (printf("%d\n", data->values[i]) < 0)
            fail("printf");
    }
    if (munmap(data, size) < 0 || fflush(stdout) != 0)
        fail("munmap/output");
    return status != 0;
}
