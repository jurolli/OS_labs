#ifndef ARRAYS_H
#define ARRAYS_H

#include <stddef.h>

typedef struct {
    int **data;
    int *result;
    size_t k;
    size_t n;
} Arrays;

int arrays_init(Arrays *a, size_t k, size_t n);
void arrays_free(Arrays *a);
void arrays_fill(Arrays *a);
void arrays_sum_serial(const Arrays *a);

#endif
