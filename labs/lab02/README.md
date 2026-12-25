# 实验二 数据的存储与运算

本实验观察整数 , 浮点数和指令在机器中的表示与运行方式 .
每个题目单独放在一个 `tNN-` 目录中 . 阅读时按题目顺序分别构建和运行 .

## 环境

从仓库根目录进入实验目录，后续命令均在此执行。整组构建可跳过，单题目标会自行建立输出目录。见 [Makefile](Makefile)。默认 GCC 使用 `-m32 -O2 -std=c11`，第三题另加 `-fno-pie -no-pie`。

```sh
cd labs/lab02
```

`t03-mov-lea` 是 32 位 x86 程序 . 最终验收使用 SSH 231 上的 GCC multilib :

```sh
make clean
make
```

## t01-integer-output

源码：[t01-integer-output/main.c](t01-integer-output/main.c)

### 题目

观察有符号整数和无符号整数对同一组机器数的不同解释 .

### 思路

程序分别用 `int32_t` 和 `uint32_t` 保存数据 . `0x80000000` 作为有符号数解释时是 `-2147483648` , 作为无符号数解释时是 `2147483648` . `0xffffff9c` 作为无符号数输出时是 `4294967196` .

### 运行

```sh
make build/t01-integer-output
./build/t01-integer-output
objdump -d -Mintel --disassemble=main ./build/t01-integer-output
```

重点观察 `signed` 和 `unsigned` 两行 . 位模式相同 , 输出值取决于变量类型和 `printf` 使用的格式说明符 .

### 完成标准

输出应包含 :

```text
signed:   ai=100 bi=-2147483648 ci=-100
unsigned: au=100 bu=2147483648 cu=4294967196
```

## t02-float-conversion

源码：[t02-float-conversion/main.c](t02-float-conversion/main.c)

### 题目

观察整数转换为浮点数 , 以及浮点数转换回整数时的机器数变化 .

### 思路

`INT32_MAX` 不能被 `float` 精确保存 . 转换为 `float` 后 , 结果会按照单精度格式舍入 . 程序用 `memcpy` 读取 `float` 的 32 位表示 , 避免使用不安全的指针强制转换 .

### 运行

```sh
make build/t02-float-conversion
./build/t02-float-conversion
objdump -d -Mintel --disassemble=main ./build/t02-float-conversion
```

优化可能把常量转换提前到编译期，不一定能找到运行时转换指令。重点比较 `i1` 和 `i2` , 以及 `f1` 和 `f2` 的十六进制浮点表示和 `bits` 行 . `f1` 来源于较大的整数常量 , `f2` 来源于整数转换后的结果 , 两者不应被当作同一个浮点值 .

### 完成标准

记录四组位模式并解释舍入和越界。以下是原有示例，不是可移植断言：两次浮点转整数都超出 int32_t 范围，C11 不规定结果。

```text
i1 = 2147483647 bits = 0x7fffffff
i2 = 2147483647 bits = 0x7fffffff
f1 = 0x1.30eca8p+35 bits = 0x51187654
f2 = 0x1p+31 bits = 0x4f000000
```

## t03-mov-lea

源码：[t03-mov-lea/main.c](t03-mov-lea/main.c)

### 题目

结合 32 位 AT&T 汇编 , 观察 `eax` , `ebx` , `ecx` 在读取数组元素时的作用 .

### 思路

程序先用 `lea` 计算 `values[0]` 的地址 , 再用 `mov` 读取该地址中的值 . 然后把 `ecx` 设为数组下标 `1` , 用比例因子 `4` 计算下一个 `uint32_t` 元素的地址 , 最后读取 `values[1]` .

源文件中的内联汇编使用 AT&T 写法 . 例如 `(%eax)` 表示以内存地址寄存器 `eax` 指向的内容作为操作数 .

### 运行

```sh
make build/t03-mov-lea
./build/t03-mov-lea
```

应看到 :

```text
ebx after mov p[0] = 0x12345678
ecx index         = 0x00000001
ebx after mov p[1] = 0x11223344
```

`eax` 的地址值会随每次运行的栈位置变化 . 两个地址之间应相差 `4` 字节 .

如果要对照机器指令 :

```sh
objdump -d -Mintel build/t03-mov-lea
```

### 完成标准

程序在 32 位 Linux 环境中编译成功 , 并且 `p[0]` 和 `p[1]` 的地址与值都正确 .

## t04-bit-and

源码：[t04-bit-and/main.c](t04-bit-and/main.c)

### 题目

只使用 `~` 和 `|` 实现 :

```c
int bitAnd(int x, int y)
```

### 思路

根据德摩根定律 :

```text
x & y = ~(~x | ~y)
```

### 运行

```sh
make build/t04-bit-and
./build/t04-bit-and
```

应看到 :

```text
bitAnd(6, 5) = 4
```

### 完成标准

`bit_and` 的函数体只使用题目允许的 `~` 和 `|` , 并正确返回 `4` .

## t05-less-or-equal

源码：[t05-less-or-equal/main.c](t05-less-or-equal/main.c)

### 题目

只使用题目规定的位运算和加法 , 实现 :

```c
int isLessOrEqual(int x, int y)
```

### 思路

先取出 `x` 和 `y` 的符号位 . 如果符号不同 , 负数一定小于非负数 . 如果符号相同 , 通过 `y + (~x + 1)` 得到补码差值 , 再观察差值的符号位 .

### 运行

```sh
make build/t05-less-or-equal
./build/t05-less-or-equal
```

应至少正确处理 :

```text
isLessOrEqual(4, 5) = 1
isLessOrEqual(5, 4) = 0
isLessOrEqual(-2147483648, 2147483647) = 1
isLessOrEqual(2147483647, -2147483648) = 0
```

### 完成标准

核对五行结果依次为 `1、0、1、0、1`。退出码只检查前两例。源码用 `sizeof(int) * CHAR_BIT - 1` 求移位量，若按 PDF 严格限定运算符，`*` 和 `-` 不在白名单中。

## 整体检查

完成逐题阅读后 , 再使用下面的命令一次性回归 :

```sh
make check
```

`make check` 只是汇总检查 , 不替代上面的逐题步骤 .

## 阅读入口

- [../../docs/lab02.md](../../docs/lab02.md) : 更详细的逐题解释 .
- [./实验二.pdf](./实验二.pdf) : 原始实验要求 .
