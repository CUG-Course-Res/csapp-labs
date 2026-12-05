#include <stdio.h>

static void swap_by_value(int x, int y)
{
    int temporary = x;
    x = y;
    y = temporary;
    printf("inside value call: x=%d y=%d\n", x, y);
}

static void swap_by_address(int *x, int *y)
{
    int temporary = *x;
    *x = *y;
    *y = temporary;
}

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
