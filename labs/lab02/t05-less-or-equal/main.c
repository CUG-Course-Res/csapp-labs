#include <limits.h>
#include <stdio.h>

static int is_less_or_equal(int x, int y)
{
    const unsigned ux = (unsigned)x;
    const unsigned uy = (unsigned)y;
    const unsigned sign_x = ux >> (sizeof(int) * CHAR_BIT - 1);
    const unsigned sign_y = uy >> (sizeof(int) * CHAR_BIT - 1);
    const unsigned different_signs = sign_x ^ sign_y;
    const unsigned difference = uy + (~ux + 1u);
    const unsigned difference_nonnegative =
        ((difference >> (sizeof(int) * CHAR_BIT - 1)) ^ 1u);

    return (int)((different_signs & sign_x) |
                 ((different_signs ^ 1u) & difference_nonnegative));
}

int main(void)
{
    const int cases[][2] = {
        {4, 5},
        {5, 4},
        {INT_MIN, INT_MAX},
        {INT_MAX, INT_MIN},
        {-1, 0},
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const int x = cases[i][0];
        const int y = cases[i][1];
        printf("isLessOrEqual(%d, %d) = %d\n",
               x, y, is_less_or_equal(x, y));
    }

    return is_less_or_equal(4, 5) && !is_less_or_equal(5, 4) ? 0 : 1;
}
