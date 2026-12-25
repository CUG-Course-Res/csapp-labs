#include <stdio.h>

/*
 * x 和 y 是调用者传入的两个整数副本。
 * 交换并打印副本，不改变调用者的变量。
 */
static void swap_by_value(int x, int y)
{
    int temporary = x;
    x = y;
    y = temporary;
    printf("inside value call: x=%d y=%d\n", x, y);
}

/*
 * x 和 y 分别指向调用者的两个整数。
 * 通过指针交换这两个整数，结果直接写回原变量。
 */
static void swap_by_address(int *x, int *y)
{
    int temporary = *x;
    *x = *y;
    *y = temporary;
}

/*
 * 无需输入，用同一对变量对比两种调用方式。
 * 打印每次调用后的值，最终交换成功返回 0，否则返回 1。
 */
int main(void)
{
    int a = 15;
    int b = 22;

    swap_by_value(a, b);
    printf("after value call:   a=%d b=%d\n", a, b);

    swap_by_address(&a, &b);
    printf("after address call: a=%d b=%d\n", a, b);
    return (a == 22 && b == 15) ? 0 : 1;
}
