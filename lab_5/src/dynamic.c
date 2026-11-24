#include "commands.h"
#include <dlfcn.h>
#include <stdio.h>

#ifdef __APPLE__
#define LIB_DIR "@loader_path/"
#else
#define LIB_DIR "$ORIGIN/"
#endif

int main(void)
{
    const char *paths[] = {LIB_DIR "libfirst.so", LIB_DIR "libsecond.so"};
    int index = 0;
    puts("1 A B шаг | 2 числа | 0 — смена библиотеки | Ctrl+D — выход");

    for (;;) {
        void *library = dlopen(paths[index], RTLD_NOW);
        if (!library) {
            fprintf(stderr, "%s\n", dlerror());
            return 1;
        }
        Functions functions;
        functions.integral = dlsym(library, "SinIntegral");
        functions.sort = dlsym(library, "Sort");
        int status = -1;
        if (!functions.integral || !functions.sort) {
            fprintf(stderr, "В библиотеке отсутствует SinIntegral или Sort\n");
        } else {
            printf("Библиотека %d\n", index + 1);
            status = read_commands(functions);
        }
        if (dlclose(library) != 0) {
            fprintf(stderr, "%s\n", dlerror());
            return 1;
        }
        if (status <= 0)
            return status < 0;
        index = 1 - index;
    }
}
