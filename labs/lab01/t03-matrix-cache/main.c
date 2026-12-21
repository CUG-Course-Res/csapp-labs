#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double seconds_between(const struct timespec *start,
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

static void fill_matrix(float *matrix, size_t count, unsigned multiplier)
{
    for (size_t i = 0; i < count; ++i) {
        matrix[i] = (float)(i % multiplier + 1) / (float)multiplier;
    }
}

int main(int argc, char **argv)
{
    const size_t n = argc == 2 ? (size_t)strtoul(argv[1], NULL, 10) : 1024;
    if (n == 0 || n > 2048) {
        fprintf(stderr, "matrix size must be between 1 and 2048\n");
        return 2;
    }

    const size_t count = n * n;
    float *a = calloc(count, sizeof(*a));
    float *b = calloc(count, sizeof(*b));
    float *c = calloc(count, sizeof(*c));
    if (a == NULL || b == NULL || c == NULL) {
        fprintf(stderr, "matrix allocation failed\n");
        free(a);
        free(b);
        free(c);
        return 1;
    }

    fill_matrix(a, count, 17);
    fill_matrix(b, count, 13);

    struct timespec start;
    struct timespec end;

    clock_gettime(CLOCK_MONOTONIC, &start);
    multiply_ijk(a, b, c, n);
    clock_gettime(CLOCK_MONOTONIC, &end);
    const double ijk_time = seconds_between(&start, &end);
    const float ijk_sample = c[(n / 2) * n + n / 2];

    memset(c, 0, count * sizeof(*c));
    clock_gettime(CLOCK_MONOTONIC, &start);
    multiply_ikj(a, b, c, n);
    clock_gettime(CLOCK_MONOTONIC, &end);
    const double ikj_time = seconds_between(&start, &end);
    const float ikj_sample = c[(n / 2) * n + n / 2];

    printf("size = %zux%zu\n", n, n);
    printf("ijk: %.6f s sample = %.6f\n", ijk_time, ijk_sample);
    printf("ikj: %.6f s sample = %.6f\n", ikj_time, ikj_sample);

    free(a);
    free(b);
    free(c);
    return 0;
}
