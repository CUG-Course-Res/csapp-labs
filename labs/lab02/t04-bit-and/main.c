#include <assert.h>
#include <stdio.h>

static int bit_and(int x, int y)
{
    return ~(~x | ~y);
}

int main(void)
{
    assert(bit_and(6, 5) == 4);
    printf("bitAnd(6, 5) = %d\n", bit_and(6, 5));
    return 0;
}
