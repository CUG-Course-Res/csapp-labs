#include <stdio.h>

static void swap_without_temp(int *x, int *y)
{
    if (x == y) {
        return;
    }

    *x ^= *y;
    *y ^= *x;
    *x ^= *y;
}

int main(void)
{
    int a = 2021;
    int b = 191;

    printf("before: a=%d b=%d\n", a, b);
    swap_without_temp(&a, &b);
    printf("after:  a=%d b=%d\n", a, b);

    return a == 191 && b == 2021 ? 0 : 1;
}
