/* 实验二 2.3：弯引号改为半角，void main() 改为 int main() 以正常返回。 */
#include "stdio.h"
int main()
{
    int p[2]={0x12345678,0x11223344};
    asm
    (
        "lea -0x14(%ebp),%eax\n\t"
        "mov -0x14(%ebp),%ebx\n\t"
        "mov $1,%ecx\n\t"
        "lea -0x14(%ebp,%ecx,4),%eax\n\t"
        "mov -0x14(%ebp,%ecx,4),%ebx\n\t"
    );
    printf("understand mov and lea\n");
}
