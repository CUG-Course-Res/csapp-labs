#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t values[2] = {0x12345678u, 0x11223344u};
    uint32_t address0;
    uint32_t address1;
    uint32_t value0;
    uint32_t value1;
    uint32_t index;

    __asm__ volatile(
        "leal 0(%[base]), %%eax\n\t"
        "movl %%eax, %[address0]\n\t"
        "movl (%%eax), %%ebx\n\t"
        "movl %%ebx, %[value0]\n\t"
        "movl $1, %%ecx\n\t"
        "leal (%%eax, %%ecx, 4), %%eax\n\t"
        "movl %%eax, %[address1]\n\t"
        "movl (%%eax), %%ebx\n\t"
        "movl %%ebx, %[value1]\n\t"
        "movl %%ecx, %[index]\n\t"
        : [address0] "=m"(address0),
          [value0] "=m"(value0),
          [address1] "=m"(address1),
          [value1] "=m"(value1),
          [index] "=m"(index)
        : [base] "r"(values)
        : "eax", "ebx", "ecx", "memory");

    printf("eax after lea p[0] = 0x%08" PRIx32 "\n", address0);
    printf("ebx after mov p[0] = 0x%08" PRIx32 "\n", value0);
    printf("ecx index         = 0x%08" PRIx32 "\n", index);
    printf("eax after lea p[1] = 0x%08" PRIx32 "\n", address1);
    printf("ebx after mov p[1] = 0x%08" PRIx32 "\n", value1);
    printf("p[0]: address=0x%08" PRIx32 " value=0x%08" PRIx32 "\n",
           address0, value0);
    printf("p[1]: address=0x%08" PRIx32 " value=0x%08" PRIx32 "\n",
           address1, value1);
    return value0 == values[0] && value1 == values[1] ? 0 : 1;
}
