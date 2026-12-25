# 2.1 为什么两次打印的数字不同？

[原题 2.1](../实验二.pdf) 给出三对整数。先看最容易误判的 `ci` 和 `cu`：一个打印为负数，另一个接近 43 亿。传给输出函数的位真的变了吗？

## 1. 源码：先看类型

[main.c](main.c) 保留题目的六个变量，用每组的一个数初始化另一个。`int ci = -100; unsigned cu = (unsigned)ci;` 中，转换到 32 位无符号类型按模 $2^{32}$ 计算，所以 `cu` 是 $4294967296-100=4294967196$。

反方向的 `int bi = (int)bu;` 要单独看。`2147483648u` 超过 32 位 `int` 上限，这个转换在 C11 中由实现定义。本次 GCC 保留原位，按补码解释。它和下一题的浮点越界转换不同。

## 2. 指令：两次调用究竟传了什么？

在 [Lab 2](../README.md) 目录执行（服务器 GCC 13.3.0，32 位，默认 `-O2`）：

```sh
make -B build/t01-integer-output
./build/t01-integer-output
objdump -Mintel --no-show-raw-insn --disassemble=main build/t01-integer-output
```

以下摘自 `main`。Intel 语法中目标写在左边。`push` 把参数压入栈，`lea` 在这里算出格式字符串的地址，`call` 调用输出函数。

```asm
107d: push 0xffffff9c
107f: push 0x80000000
1084: lea  eax,[ebx-0x1fd0]
108a: push 0x64
108c: push eax
108d: push 0x2
108f: call 1040 <__printf_chk@plt>

1097: lea  eax,[ebx-0x1fb3]
109d: push 0xffffff9c
109f: push 0x80000000
10a4: push 0x64
10a6: push eax
10a7: push 0x2
10a9: call 1040 <__printf_chk@plt>
```

本次二进制调用的是带检查的 `__printf_chk`。按压栈顺序，先放第三、第二、第一项，再放格式串地址，最后的 `2` 是检查标志，不是第四个待打印整数。两次的三个数完全相同，变的是 `lea` 得到的格式串地址。编译器直接用了常量，没必要为六个名字各分配一个栈位置。

## 3. 结果：按格式解释同一组位

| 参数 | 传入的 32 位 | `%d` 有符号 | `%u` 无符号 |
|---|---|---:|---:|
| ai / au | `0x00000064` | 100 | 100 |
| bi / bu | `0x80000000` | -2147483648 | 2147483648 |
| ci / cu | `0xffffff9c` | -100 | 4294967196 |

```text
signed:   ai=100 bi=-2147483648 ci=-100
unsigned: au=100 bu=2147483648 cu=4294967196
```

检查方法：最高位为 1 时，从无符号数减去 $2^{32}$ 就得到同位补码值。源码给两种格式传的是各自匹配的类型，不能把随意混用格式符当作类型转换。
