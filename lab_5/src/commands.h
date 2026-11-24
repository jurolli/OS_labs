#ifndef COMMANDS_H
#define COMMANDS_H

typedef struct {
    float (*integral)(float, float, float);
    int *(*sort)(int *);
} Functions;

int read_commands(Functions functions);

#endif
