# 2.4 只用取反和按位或实现按位与

## 1. 从一位推到整个整数

[原题 2.4](../实验二.pdf) 的 `bitAnd` 对应 [main.c](main.c) 的 `bit_and`。一位结果要为 1，两个输入就都不能为 0。先取反，让原来的 0 变成 1；再用或检查是否至少有一位原来为 0；最后把判断反过来：

```c
return ~(~x | ~y);
```

这是德摩根律。计算表达式只用 `~` 和 `|`。`main` 里的 `==` 是验证结果，不参与实现。6 的低四位是 `0110`，5 是 `0101`，共同的 1 只有权值为 4 的那一位。

## 2. 先看默认程序为什么没有三次取反

在 [Lab 2](../README.md) 目录执行（服务器 GCC 13.3.0，32 位，默认 `-O2`）：

```sh
make -B build/t04-bit-and
./build/t04-bit-and
objdump -M att --no-show-raw-insn --disassemble=main build/t04-bit-and
```

```asm
107d:	push   $0x4
107f:	lea    -0x1fd0(%ebx),%eax
1085:	push   %eax
1086:	push   $0x2
1088:	call   1040 <__printf_chk@plt>
```

`int result = bit_and(6, 5);` 的两个输入都是常量。编译器在编译时就算出了 4，这叫常量折叠。`push $0x4` 压入立即数 4。`lea` 把格式串地址写入 `%eax`，接着 `push %eax` 压入地址，`push $0x2` 压入检查标志。这里不能从打印的 4 看出原式用了哪些运算符。

## 3. 单独观察接收参数的函数

```sh
gcc -m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic t04-bit-and/main.c -o build/t04-bit-and-O0
objdump -M att --no-show-raw-insn --disassemble=bit_and build/t04-bit-and-O0
```

```asm
11aa:	mov    0x8(%ebp),%eax
11ad:	and    0xc(%ebp),%eax
11b0:	pop    %ebp
11b1:	ret
```

`0x8(%ebp)` 和 `0xc(%ebp)` 是本函数的两个 32 位参数位置。AT&T 双操作数指令先写源、后写目标。`mov` 从第一个位置读出 x 写入 `%eax`，`and 0xc(%ebp),%eax` 再读出 y 与 `%eax` 按位与，结果仍在 32 位的 `%eax` 中。返回时调用者从 `%eax` 取结果。即使 `-O0`，编译器仍能把等价表达式直接翻成 `and`。限制检查的是 C 源式，不是处理器指令名。

## 4. 核对结果和边界

默认程序实际打印 `bitAnd(6, 5) = 4`。为了不改变题目输出，另外在观察版用 GDB 直接调用函数：

```sh
gdb -q -batch -ex start -ex 'p bit_and(0,-1)' -ex 'p bit_and(-1,-2147483647-1)' -ex 'p bit_and(2147483647,-2147483647-1)' build/t04-bit-and-O0
```

```text
$1 = 0
$2 = -2147483648
$3 = 0
```

第一组中 0 清掉全部位。第二组中 -1 全为 1，保留最小整数的唯一最高位。第三组中最大正整数只有低 31 位为 1，与最小整数没有共同的 1，所以结果为 0。
