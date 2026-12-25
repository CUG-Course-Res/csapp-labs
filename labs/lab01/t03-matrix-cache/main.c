#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define N 1024

// 每个矩阵占 4 MiB，使用静态存储，避免占用函数栈。
static float a[N][N], b[N][N];
static float result_ijk[N][N], result_ikj[N][N];

/*
 * 读取单调时钟，返回以秒为单位的时间。
 * 无参数，两次读数之差就是经过的时间。
 */
static double now_seconds(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1.0e9;
}

/*
 * 按 ijk 顺序计算矩阵乘积。
 * a 和 b 分别是左、右输入矩阵，c 是已清零的结果矩阵。
 */
static void multiply_ijk(float a[N][N], float b[N][N], float c[N][N])
{
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            // k 变化时沿 b 的一列读取，相邻两次跨过一整行。
            for (int k = 0; k < N; k++) {
                c[i][j] += a[i][k] * b[k][j];
            }
        }
    }
}

/*
 * 按 ikj 顺序计算矩阵乘积。
 * a 和 b 分别是左、右输入矩阵，c 是已清零的结果矩阵。
 */
static void multiply_ikj(float a[N][N], float b[N][N], float c[N][N])
{
    for (int i = 0; i < N; i++) {
        for (int k = 0; k < N; k++) {
            // j 变化时沿 b 和 c 的行连续访问，重复使用同一个 a[i][k]。
            for (int j = 0; j < N; j++) {
                c[i][j] += a[i][k] * b[k][j];
            }
        }
    }
}

/*
 * 用同一组固定输入比较两种循环顺序，无需命令行参数。
 * 打印耗时和中心元素；全部元素通过比较返回 0，否则返回 1。
 */
int main(void)
{
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            int index = i * N + j;
            a[i][j] = (index % 17 + 1) / 17.0f;
            b[i][j] = (index % 13 + 1) / 13.0f;
        }
    }

    // 两种写法都用 +=，各自在计时前清零，只计矩阵乘法的耗时。
    memset(result_ijk, 0, sizeof(result_ijk));
    double start = now_seconds();
    multiply_ijk(a, b, result_ijk);
    double ijk_time = now_seconds() - start;

    memset(result_ikj, 0, sizeof(result_ikj));
    start = now_seconds();
    multiply_ikj(a, b, result_ikj);
    double ikj_time = now_seconds() - start;

    printf("size = %dx%d\n", N, N);
    printf("ijk: %.6f s sample = %.6f\n", ijk_time, result_ijk[N / 2][N / 2]);
    printf("ikj: %.6f s sample = %.6f\n", ikj_time, result_ikj[N / 2][N / 2]);

    // 允许浮点中间结果在寄存器和内存中舍入产生的微小差异。
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            float x = result_ijk[i][j];
            float y = result_ikj[i][j];
            if (!isfinite(x) || !isfinite(y) || fabsf(x - y) > 1e-5f * fabsf(x)) {
                fprintf(stderr, "Mismatch at [%d][%d]: %f vs %f\n", i, j, x, y);
                return 1;
            }
        }
    }
    return 0;
}
