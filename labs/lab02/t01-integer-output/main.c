#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    const int32_t ai = 100;
    const int32_t bi = (int32_t)UINT32_C(2147483648);
    const int32_t ci = -100;
    const uint32_t au = 100;
    const uint32_t bu = UINT32_C(2147483648);
    const uint32_t cu = UINT32_C(0xffffff9c);

    printf("signed:   ai=%" PRId32 " bi=%" PRId32 " ci=%" PRId32 "\n",
           ai, bi, ci);
    printf("unsigned: au=%" PRIu32 " bu=%" PRIu32 " cu=%" PRIu32 "\n",
           au, bu, cu);
    return 0;
}
