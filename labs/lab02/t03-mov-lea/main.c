#include <inttypes.h>
#include <stdio.h>

/*
 * 无需输入，对比 lea 得到的元素地址和 mov 读出的元素值。
 * 打印寄存器快照，两个读数均与数组一致时返回 0，否则返回 1。
 */
int main(void)
{
    uint32_t p[2] = {0x12345678u, 0x11223344u};
    uint32_t address0, address1;
    uint32_t value0, value1;
    uint32_t index;

    // 寄存器会被下一次寻址复用，先把每一步的结果保存给 printf。
    __asm__ volatile(
        "leal 0(%[base]), %%eax\n\t"
        "movl %%eax, %[address0]\n\t"
        "movl (%%eax), %%ebx\n\t"
        "movl %%ebx, %[value0]\n\t"
        // eax 仍指向 p[0]，下标乘以 4 才是字节偏移。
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
        : [base] "r"(p)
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
    return value0 == p[0] && value1 == p[1] ? 0 : 1;
}
