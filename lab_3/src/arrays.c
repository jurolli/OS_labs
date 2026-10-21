#include "arrays.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int arrays_init(Arrays *a, size_t k, size_t n)
{
    size_t i;

    a->k = k;
    a->n = n;
    a->data = NULL;
    a->result = NULL;

    a->data = calloc(k, sizeof(int *));
    if (a->data == NULL) {
        perror("calloc data");
        return -1;
    }

    for (i = 0; i < k; i++) {
        a->data[i] = calloc(n, sizeof(int));
        if (a->data[i] == NULL) {
            perror("calloc row");
            arrays_free(a);
            return -1;
        }
    }

    a->result = calloc(n, sizeof(int));
    if (a->result == NULL) {
        perror("calloc result");
        arrays_free(a);
        return -1;
    }

    return 0;
}

void arrays_free(Arrays *a)
{
    size_t i;

    if (a->data != NULL) {
        for (i = 0; i < a->k; i++)
            free(a->data[i]);
        free(a->data);
        a->data = NULL;
    }
    free(a->result);
    a->result = NULL;
}

void arrays_fill(Arrays *a)
{
    size_t i, j;

    for (i = 0; i < a->k; i++)
        for (j = 0; j < a->n; j++)
            a->data[i][j] = (int)((i + 1) * (j + 1) % 17);
}

void arrays_sum_serial(const Arrays *a)
{
    size_t i, j;

    memset(a->result, 0, a->n * sizeof(int));
    for (i = 0; i < a->k; i++)
        for (j = 0; j < a->n; j++)
            a->result[j] += a->data[i][j];
}
