#include <limits.h>
#include <stdio.h>

/*
 * 比较左操作数 x 和右操作数 y，按题目限制使用位运算和加法。
 * x 小于或等于 y 时返回 1，否则返回 0。
 */
static int is_less_or_equal(int x, int y)
{
    unsigned x_bits = (unsigned)x;
    unsigned y_bits = (unsigned)y;
    unsigned sign_x = x_bits >> 31;
    unsigned sign_y = y_bits >> 31;
    unsigned different_signs = sign_x ^ sign_y;

    // 用无符号加法计算 y - x 的低 32 位，避免有符号溢出。
    unsigned difference = y_bits + (~x_bits + 1u);
    unsigned nonnegative = !(difference >> 31);

    // 异号只看 x 是否为负；同号时差值的符号才可靠。
    unsigned less_if_opposite = different_signs & sign_x;
    unsigned less_or_equal_if_same = (!different_signs) & nonnegative;
    return less_if_opposite | less_or_equal_if_same;
}

/*
 * 无需输入，打印普通整数和符号边界的比较结果。
 * 两个基本样例均正确时返回 0，否则返回 1。
 */
int main(void)
{
    const int cases[][2] = {
        {4, 5},
        {5, 4},
        {INT_MIN, INT_MAX},
        {INT_MAX, INT_MIN},
        {-1, 0},
    };

    const size_t case_count = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0; i < case_count; ++i) {
        const int x = cases[i][0];
        const int y = cases[i][1];
        printf("isLessOrEqual(%d, %d) = %d\n",
               x, y, is_less_or_equal(x, y));
    }

    return is_less_or_equal(4, 5) && !is_less_or_equal(5, 4) ? 0 : 1;
}
