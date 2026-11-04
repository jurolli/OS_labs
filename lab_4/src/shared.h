#ifndef SHARED_H
#define SHARED_H

#include <stddef.h>

typedef struct {
    size_t count;
    int values[];
} Shared;

#endif
