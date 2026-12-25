# 实验二 数据的存储与运算

对照数值、位模式和地址，分析同一组二进制位在不同操作中的含义。

[实验题目](实验二.pdf) · [构建规则](Makefile)

## Quick Start

在本实验目录按题选择一条命令，直接运行已有程序。

1. 同一位模式，两种解释

```sh
./build/t01-integer-output
```

2. 整数与单精度往返

```sh
./build/t02-float-conversion
```

3. 地址计算与内存读取

```sh
./build/t03-mov-lea
```

4. 用取反与按位或实现按位与

```sh
./build/t04-bit-and
```

5. 用符号位判断大小

```sh
./build/t05-less-or-equal
```

## 题解概览

1. 把 `0xffffff9c` 分别解释为 `4294967196` 和 `-100`。 [源码与反汇编](t01-integer-output/) · [推导](details/t01-integer-output.md)

2. 观察 `INT32_MAX` 转为 `float` 时为什么会舍入到 $2^{31}$。 [源码与反汇编](t02-float-conversion/) · [推导](details/t02-float-conversion.md)

3. 用 `lea` 计算数组元素的地址，用 `mov` 读取内容。 [源码与反汇编](t03-mov-lea/) · [推导](details/t03-mov-lea.md)

4. 只用 `~` 和 `|` 实现按位与，`bitAnd(6, 5)` 得到 `4`。 [源码与反汇编](t04-bit-and/) · [推导](details/t04-bit-and.md)

5. 先比较符号，再用差值的符号判断 `x <= y`。 [源码与反汇编](t05-less-or-equal/) · [推导](details/t05-less-or-equal.md)
