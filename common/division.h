#ifndef DIVISION_H
#define DIVISION_H

#include <sys/types.h>

enum { DONE, RESULT, INVALID, ZERO_DIVISOR };

int next_result(int *result);
int open_input(void);
void run_child(const char *program, int input, int output);
int wait_child(pid_t pid);
void fail(const char *operation);

#endif
