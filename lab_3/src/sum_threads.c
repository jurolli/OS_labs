#define _GNU_SOURCE
#include "arrays.h"

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    Arrays *arrays;
    size_t begin, end;
    int *partial;
    int quiet;
} Job;

static void *worker(void *arg)
{
    Job *job = arg;
    Arrays *a = job->arrays;
    if (!job->quiet) {
#ifdef __linux__
        unsigned long tid = gettid();
#else
        uint64_t id;
        if (pthread_threadid_np(NULL, &id) != 0) {
            fprintf(stderr, "Не удалось получить TID\n");
            return job;
        }
        unsigned long tid = id;
#endif
        fprintf(stderr, "PID=%d TID=%lu [%zu, %zu)\n",
                getpid(), tid, job->begin, job->end);
    }

    if (job->partial) {
        for (size_t i = job->begin; i < job->end; i++)
            for (size_t j = 0; j < a->n; j++)
                job->partial[j] += a->data[i][j];
    } else {
        for (size_t i = 0; i < a->k; i++)
            for (size_t j = job->begin; j < job->end; j++)
                a->result[j] += a->data[i][j];
    }
    return NULL;
}

static int parallel_sum(Arrays *a, size_t count, int quiet)
{
    int by_arrays = a->k > a->n;
    size_t length = by_arrays ? a->k : a->n;
    pthread_t *threads = calloc(count, sizeof(*threads));
    Job *jobs = calloc(count, sizeof(*jobs));
    size_t started = 0;
    if (!threads || !jobs) {
        perror("calloc");
        free(threads);
        free(jobs);
        return -1;
    }

    for (size_t i = 0; i < count; i++) {
        jobs[i].arrays = a;
        jobs[i].quiet = quiet;
        jobs[i].begin = length * i / count;
        jobs[i].end = length * (i + 1) / count;
        if (by_arrays) {
            jobs[i].partial = calloc(a->n, sizeof(int));
            if (!jobs[i].partial) {
                perror("calloc partial");
                break;
            }
        }
        int error = pthread_create(&threads[i], NULL, worker, &jobs[i]);
        if (error) {
            fprintf(stderr, "pthread_create: %s\n", strerror(error));
            free(jobs[i].partial);
            break;
        }
        started++;
    }

    int failed = started != count;
    for (size_t i = 0; i < started; i++) {
        void *result;
        int error = pthread_join(threads[i], &result);
        if (error) {
            fprintf(stderr, "pthread_join: %s\n", strerror(error));
            exit(EXIT_FAILURE);
        }
        if (result)
            failed = 1;
        if (by_arrays) {
            for (size_t j = 0; j < a->n; j++)
                a->result[j] += jobs[i].partial[j];
            free(jobs[i].partial);
        }
    }
    free(jobs);
    free(threads);
    return failed ? -1 : 0;
}

static double now(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) < 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return time.tv_sec + time.tv_nsec / 1e9;
}

static size_t positive(const char *text, long max)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno || *end || value < 1 || value > max) {
        fprintf(stderr, "Ожидается число от 1 до %ld, получено %s\n", max, text);
        exit(EXIT_FAILURE);
    }
    return value;
}

int main(int argc, char **argv)
{
    int quiet = argc > 1 && strcmp(argv[argc - 1], "--quiet") == 0;
    if (quiet)
        argc--;
    if (argc < 2 || argc > 4) {
        fprintf(stderr, "Запуск: %s max_threads [K] [N] [--quiet]\n", argv[0]);
        return 1;
    }
    size_t count = positive(argv[1], INT_MAX);
    size_t k = argc > 2 ? positive(argv[2], INT_MAX / 16) : 8;
    size_t n = argc > 3 ? positive(argv[3], INT_MAX) : 1000000;
    size_t length = k > n ? k : n;
    if (count > length)
        count = length;
    printf("PID=%d K=%zu N=%zu threads=%zu split=%s\n",
           getpid(), k, n, count, k > n ? "arrays" : "indices");

    if (fflush(stdout) != 0) {
        perror("fflush");
        return 1;
    }
    Arrays a;
    if (arrays_init(&a, k, n) < 0)
        return 1;
    arrays_fill(&a);
    double start = now();
    if (parallel_sum(&a, count, quiet) < 0) {
        arrays_free(&a);
        return 1;
    }
    double parallel = now() - start;

    int *saved = malloc(n * sizeof(int));
    if (!saved) {
        perror("malloc");
        arrays_free(&a);
        return 1;
    }
    memcpy(saved, a.result, n * sizeof(int));
    start = now();
    arrays_sum_serial(&a);
    double serial = now() - start;
    int match = memcmp(saved, a.result, n * sizeof(int)) == 0;
    free(saved);
    if (!match) {
        fprintf(stderr, "Результаты различаются\n");
        arrays_free(&a);
        return 1;
    }
    printf("OK serial=%.9f parallel=%.9f", serial, parallel);
    if (parallel > 0 && serial > 0)
        printf(" speedup=%.3f efficiency=%.3f", serial / parallel, serial / parallel / count);
    printf("\nresult:");
    for (size_t j = 0; j < n && j < 8; j++)
        printf(" %d", a.result[j]);
    printf("\n");
    arrays_free(&a);
    return 0;
}
