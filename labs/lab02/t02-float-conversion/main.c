#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t float_bits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

int main(void)
{
    const int32_t i1 = INT32_MAX;
    const uint64_t f1_integer = UINT64_C(0x987654321);
    const float f1 = (float)f1_integer;
    const float ftemp = (float)i1;
    const int32_t i2 = (int32_t)ftemp;
    const int32_t itemp = (int32_t)f1;
    const float f2 = (float)itemp;

    printf("i1 = %" PRId32 " bits = 0x%08" PRIx32 "\n",
           i1, (uint32_t)i1);
    printf("i2 = %" PRId32 " bits = 0x%08" PRIx32 "\n",
           i2, (uint32_t)i2);
    printf("f1 = %a bits = 0x%08" PRIx32 "\n",
           (double)f1, float_bits(f1));
    printf("f2 = %a bits = 0x%08" PRIx32 "\n",
           (double)f2, float_bits(f2));
    return 0;
}
