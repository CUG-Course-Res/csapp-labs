#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/*
 * 读取单精度数 value 的存储表示。
 * 返回原始的 32 位编码，不做浮点到整数的数值转换。
 */
static uint32_t float_bits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

/*
 * 无需输入，分别观察整数和浮点数往返转换的结果。
 * 打印题目中四个变量的值和位模式，返回 0。
 */
int main(void)
{
    // 两条路径转回整数时都超出 int32_t 范围，C 不保证转换结果。
    const int32_t i1 = INT32_MAX;
    const float ftemp = (float)i1;
    const int32_t i2 = (int32_t)ftemp;

    const float f1 = (float)0x987654321;
    const int32_t itemp = (int32_t)f1;
    const float f2 = (float)itemp;

    printf("i1 = %" PRId32 " bits = 0x%08" PRIx32 "\n",
           i1, (uint32_t)i1);
    printf("i2 = %" PRId32 " bits = 0x%08" PRIx32 "\n",
           i2, (uint32_t)i2);
    printf("f1 = %a bits = 0x%08" PRIx32 "\n",
           f1, float_bits(f1));
    printf("f2 = %a bits = 0x%08" PRIx32 "\n",
           f2, float_bits(f2));
    return 0;
}
