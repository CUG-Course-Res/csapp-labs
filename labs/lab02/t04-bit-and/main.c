#include <assert.h>
#include <stdio.h>

/*
 * 用德摩根律对整数 x 和 y 逐位求与。
 * 返回两者同时为 1 的位组成的整数，只使用 ~ 和 |。
 */
static int bit_and(int x, int y)
{
    return ~(~x | ~y);
}

/*
 * 无需输入，用题目给出的 6 和 5 检查按位与。
 * 断言通过后打印结果并返回 0。
 */
int main(void)
{
    int result = bit_and(6, 5);
    assert(result == 4);
    printf("bitAnd(6, 5) = %d\n", result);
    return 0;
}
