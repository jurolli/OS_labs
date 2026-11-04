#include "division.h"
#include "shared.h"

#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void)
{
    fprintf(stderr, "[child] PID=%d\n", getpid());
    struct stat info;
    if (fstat(STDOUT_FILENO, &info) < 0)
        fail("fstat");
    if (!S_ISREG(info.st_mode) || info.st_size < (off_t)sizeof(Shared)) {
        fprintf(stderr, "Запускайте через parent\n");
        return 1;
    }
    size_t size = info.st_size;
    size_t capacity = (size - sizeof(Shared)) / sizeof(int);
    Shared *data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, STDOUT_FILENO, 0);
    if (data == MAP_FAILED)
        fail("mmap");

    data->count = 0;
    int value, status;
    while ((status = next_result(&value)) == RESULT) {
        if (data->count == capacity) {
            fprintf(stderr, "Входной файл вырос во время чтения\n");
            status = INVALID;
            break;
        }
        data->values[data->count++] = value;
    }
    if (munmap(data, size) < 0)
        fail("munmap");
    return status;
}
