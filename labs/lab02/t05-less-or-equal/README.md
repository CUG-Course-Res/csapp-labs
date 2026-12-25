# 2.5 不写比较运算符，怎样判断 x ≤ y？

## 1. 先分清什么时候可以看差值

[原题 2.5](../实验二.pdf) 的 `isLessOrEqual` 对应 [main.c](main.c) 的 `is_less_or_equal`。只看 `y - x` 的最高位可能出错。例如 x 是最小整数、y 是最大整数，数学差为 4294967295，低 32 位却是 `0xffffffff`。按补码看会误判成负数。

因此异号时直接判断 x 是否为负；同号时差值落在有符号范围内，才用它的最高位。相等时差为零，必须返回 1。

## 2. 对照源式和限制

```c
unsigned x_bits = x;
unsigned y_bits = y;
unsigned sign_x = x_bits >> 31;
unsigned sign_y = y_bits >> 31;
unsigned different_signs = sign_x ^ sign_y;
unsigned difference = y_bits + (~x_bits + 1u);
unsigned nonnegative = !(difference >> 31);
unsigned less_if_opposite = different_signs & sign_x;
unsigned less_or_equal_if_same = (!different_signs) & nonnegative;
return less_if_opposite | less_or_equal_if_same;
```

声明初始化时自动转成 `unsigned`，负数按模 $2^{32}$ 转换。右移 31 位只留下最高位。`~x_bits + 1u` 是模 $2^{32}$ 的相反数，因此即使异号时也计算差值，仍不会发生有符号溢出。最后两项只会启用其中一项。

题目允许 `! ~ & ^ | + << >>`。函数的计算只用了其中七种，没用左移；循环、打印和自检属于 `main`，不属于比较函数。

## 3. 从默认程序中找出比较过程

在 [Lab 2](../README.md) 目录执行（服务器 GCC 13.3.0，32 位，默认 `-O2`）：

```sh
make -B build/t05-less-or-equal
./build/t05-less-or-equal
objdump -Mintel --no-show-raw-insn --disassemble=main build/t05-less-or-equal
```

函数已内联，即编译器把比较放进了 `main` 的样例循环。以下为关键片段，Intel 语法左边是目标。

```asm
10f8: mov ebx,DWORD PTR [esi]
10fa: mov ecx,DWORD PTR [esi+0x4]
1100: mov eax,DWORD PTR [esi+0x4]
1103: sub ecx,ebx
1105: mov edi,ebx
1107: shr edi,0x1f
110a: shr eax,0x1f
110d: not ecx
110f: shr ecx,0x1f
```

`esi` 指向一组样例，`ebx` 读 x，`ecx` 和 `eax` 各读一份 y。`sub` 对应源式 `y_bits + (~x_bits + 1u)`。`shr` 是补零右移，`0x1f` 就是 31。此时 `edi` 和 `eax` 分别是 x 和 y 的符号位。对差值先取反再右移，得到的 `ecx` 正好对应 `nonnegative`。

```asm
1112: cmp  edi,eax
1114: not  eax
1116: sete dl
1119: and  eax,edi
111b: add  esi,0x8
111e: and  edx,ecx
1120: or   edx,eax
1122: push edx
```

`cmp` 比较的是两个符号位。中间的 `not` 不改比较标志，所以 `sete dl` 仍在同号时把 `edx` 的最低字节设为 1，否则设为 0。`and edx,ecx` 只留下同号且差非负的情况。另一边，`not eax` 和 `and eax,edi` 只在 x 负、y 非负时得到 1。`or` 合并两条路径，`push edx` 把结果传给打印函数。`add esi,0x8` 只是移到下一对整数。

例如 `(4,5)` 的差是 1，两个符号位都是 0，故 `ecx=1`、`dl=1`，异号项 `eax=0`，合并后 `edx=1`。机器指令 `sub`、`cmp` 是编译器选择的等价实现，不能据此认定源码使用了减号或比较运算符。

## 4. 核对正反例和边界

默认程序实测：

```text
isLessOrEqual(4, 5) = 1
isLessOrEqual(5, 4) = 0
isLessOrEqual(-2147483648, 2147483647) = 1
isLessOrEqual(2147483647, -2147483648) = 0
isLessOrEqual(-1, 0) = 1
```

`main` 的返回值只检查前两组。为补查相等和同为负数的情况，另编译保留函数的观察版：

```sh
gcc -m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic t05-less-or-equal/main.c -o build/t05-less-or-equal-O0
gdb -q -batch -ex start -ex 'p is_less_or_equal(-2147483647-1,-2147483647-1)' -ex 'p is_less_or_equal(2147483647,2147483647)' -ex 'p is_less_or_equal(-1,-2)' -ex 'p is_less_or_equal(0,0)' build/t05-less-or-equal-O0
```

```text
$1 = 1
$2 = 1
$3 = 0
$4 = 1
```

最小值、最大值和零各自与自身比较都返回 1；`-1` 大于 `-2`，所以第三组返回 0。
