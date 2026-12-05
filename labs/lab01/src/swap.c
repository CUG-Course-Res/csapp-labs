#include <stdio.h>

static void xor_swap(int *a, int *b)
{
    if (a == b) {
        return;
    }
    *a ^= *b;
    *b ^= *a;
    *a ^= *b;
}

int main(void)
{
    int a = 2021;
    int b = 191;

    printf("before: a=%d b=%d\n", a, b);
    xor_swap(&a, &b);
    printf("after:  a=%d b=%d\n", a, b);
    return (a == 191 && b == 2021) ? 0 : 1;
}
