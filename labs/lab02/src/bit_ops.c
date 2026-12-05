#include <limits.h>
#include <stdio.h>

int bitAnd(int x, int y)
{
    return ~(~x | ~y);
}

int isLessOrEqual(int x, int y)
{
    const int sign_x = (x >> (sizeof(int) * CHAR_BIT - 1)) & 1;
    const int sign_y = (y >> (sizeof(int) * CHAR_BIT - 1)) & 1;
    const int different_signs = sign_x ^ sign_y;
    const int difference = y + (~x + 1);
    const int difference_nonnegative =
        ((difference >> (sizeof(int) * CHAR_BIT - 1)) & 1) ^ 1;
    return (different_signs & sign_x) |
           ((different_signs ^ 1) & difference_nonnegative);
}

int main(void)
{
    const int pairs[][2] = {{6, 5}, {4, 5}, {5, 4}, {INT_MIN, INT_MAX},
                            {INT_MAX, INT_MIN}, {-1, 0}};
    for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i) {
        printf("bitAnd(%d, %d) = %d; isLessOrEqual = %d\n",
               pairs[i][0], pairs[i][1],
               bitAnd(pairs[i][0], pairs[i][1]),
               isLessOrEqual(pairs[i][0], pairs[i][1]));
    }
    return 0;
}
