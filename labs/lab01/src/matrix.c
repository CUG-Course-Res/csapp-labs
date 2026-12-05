#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef void (*multiply_fn)(const float *, const float *, float *, size_t);

static double elapsed_seconds(const struct timespec *start,
                              const struct timespec *end)
{
    return (double)(end->tv_sec - start->tv_sec) +
           (double)(end->tv_nsec - start->tv_nsec) / 1.0e9;
}

static void multiply_ijk(const float *a, const float *b, float *c, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            float sum = 0.0f;
            for (size_t k = 0; k < n; ++k) {
                sum += a[i * n + k] * b[k * n + j];
            }
            c[i * n + j] = sum;
        }
    }
}

static void multiply_ikj(const float *a, const float *b, float *c, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        for (size_t k = 0; k < n; ++k) {
            const float aik = a[i * n + k];
            for (size_t j = 0; j < n; ++j) {
                c[i * n + j] += aik * b[k * n + j];
            }
        }
    }
}

static double benchmark(multiply_fn multiply, const float *a, const float *b,
                        float *c, size_t n)
{
    struct timespec start;
    struct timespec end;
    memset(c, 0, n * n * sizeof(*c));
    clock_gettime(CLOCK_MONOTONIC, &start);
    multiply(a, b, c, n);
    clock_gettime(CLOCK_MONOTONIC, &end);
    return elapsed_seconds(&start, &end);
}

int main(int argc, char **argv)
{
    const size_t n = argc > 1 ? (size_t)strtoul(argv[1], NULL, 10) : 1024;
    if (n == 0 || n > 2048) {
        fprintf(stderr, "matrix size must be in the range 1..2048\n");
        return 2;
    }

    const size_t elements = n * n;
    float *a = calloc(elements, sizeof(*a));
    float *b = calloc(elements, sizeof(*b));
    float *c = calloc(elements, sizeof(*c));
    if (!a || !b || !c) {
        fprintf(stderr, "allocation failed for %zux%zu matrices\n", n, n);
        free(a);
        free(b);
        free(c);
        return 1;
    }

    for (size_t i = 0; i < elements; ++i) {
        a[i] = (float)((i % 17) + 1) / 17.0f;
        b[i] = (float)((i % 13) + 1) / 13.0f;
    }

    const double ijk = benchmark(multiply_ijk, a, b, c, n);
    const float ijk_sample = c[(n / 2) * n + n / 2];
    const double ikj = benchmark(multiply_ikj, a, b, c, n);
    const float ikj_sample = c[(n / 2) * n + n / 2];
    printf("size=%zux%zu\n", n, n);
    printf("ijk: %.6f s, sample=%.6f\n", ijk, ijk_sample);
    printf("ikj: %.6f s, sample=%.6f\n", ikj, ikj_sample);

    free(a);
    free(b);
    free(c);
    return 0;
}
