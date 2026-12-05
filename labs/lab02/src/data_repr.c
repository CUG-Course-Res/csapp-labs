#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void print_bits(const char *name, uint32_t bits)
{
    printf("%-8s 0x%08" PRIx32 "  ", name, bits);
    for (int bit = 31; bit >= 0; --bit) {
        putchar((bits >> bit) & 1U ? '1' : '0');
        if (bit % 4 == 0 && bit != 0) {
            putchar(' ');
        }
    }
    putchar('\n');
}

int main(void)
{
    const int32_t ai = 100;
    const uint32_t bi_bits = UINT32_C(2147483648);
    const int32_t ci = -100;
    const uint32_t cu_bits = UINT32_C(0xffffff9c);

    printf("signed:   ai=%" PRId32 " bi=%" PRId32 " ci=%" PRId32 "\n",
           ai, (int32_t)bi_bits, ci);
    printf("unsigned: au=%" PRIu32 " bu=%" PRIu32 " cu=%" PRIu32 "\n",
           (uint32_t)ai, bi_bits, cu_bits);

    const int32_t i1 = INT32_MAX;
    int32_t i2;
    float f1;
    float f2;
    uint32_t f1_bits = UINT32_C(0x87654321);
    memcpy(&f1, &f1_bits, sizeof(f1));
    f2 = (float)i1;
    i2 = (int32_t)f2;
    printf("conversion: i1=%" PRId32 " i2=%" PRId32
           " f1=%a f2=%a\n", i1, i2, (double)f1, (double)f2);
    print_bits("i1", (uint32_t)i1);
    print_bits("f1", f1_bits);
    uint32_t f2_bits;
    memcpy(&f2_bits, &f2, sizeof(f2_bits));
    print_bits("f2", f2_bits);
    return 0;
}
