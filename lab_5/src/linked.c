#include "commands.h"
#include "contract.h"
#include <stdio.h>

int main(void)
{
    Functions functions = {SinIntegral, Sort};
    int status;
    puts("1 A B шаг | 2 числа | Ctrl+D — выход");
    while ((status = read_commands(functions)) == 1)
        fprintf(stderr, "Переключение доступно в dynamic\n");
    return status < 0;
}
