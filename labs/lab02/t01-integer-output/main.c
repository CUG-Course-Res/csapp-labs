#include <stdio.h>

/*
 * 无需输入，按题目中的两种类型打印三组 32 位整数。
 * 每组共用同一位模式，打印后返回 0。
 */
int main(void)
{
    int ai = 100;                   // 0x64
    unsigned bu = 2147483648u;      // 0x80000000
    int ci = -100;                  // 0xFFFFFF9C , 1111 1111 1111 1111 1111 1111 1001 1100

    // 在实验的 GCC -m32 环境中，转换只改变对这 32 位的解释。
    unsigned au = (unsigned)ai;
    int bi = (int)bu;
    unsigned cu = (unsigned)ci;

    printf("signed:   ai=%d bi=%d ci=%d\n", ai, bi, ci);
    printf("unsigned: au=%u bu=%u cu=%u\n", au, bu, cu);
    return 0;
}
