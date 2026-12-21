# lab02 实现说明

lab02 把 C 语言中的数值和运算放回机器表示中观察 .
每一题都对应 `labs/lab02/` 下的一个 `tNN-` 目录 .

## t01-integer-output

题目要求解释有符号整数和无符号整数对同一组位模式的不同输出 .
`t01-integer-output/main.c` 使用固定宽度整数类型和对应的格式说明符打印结果 .

```sh
cd labs/lab02
make build/t01-integer-output
./build/t01-integer-output
```

重点观察 `0x80000000` 和 `0xffffff9c` 在两种类型下的解释 .

## t02-float-conversion

题目要求观察整数与浮点数互相转换时的数值变化 .
`t02-float-conversion/main.c` 用 `memcpy` 读取对象表示 , 避免把类型转换和位模式读取混为一谈 .

```sh
make build/t02-float-conversion
./build/t02-float-conversion
```

阅读输出时应分别区分数值转换结果和对象表示的十六进制位模式 .

## t03-mov-lea

题目要求结合 `mov` 和 `lea` 观察数组元素地址与数据读取 .
该程序按 32 位 x86 选项构建 , 便于与课程材料中的指令形式对照 .

```sh
make build/t03-mov-lea
./build/t03-mov-lea
objdump -d -Mintel build/t03-mov-lea
```

`mov` 负责读取或写入数据 , `lea` 负责计算地址 , 二者在反汇编中承担不同角色 .

## t04-bit-and

题目要求只使用允许的位运算实现 `bitAnd` .
`t04-bit-and/main.c` 使用德摩根律 `x & y = ~(~x | ~y)` .

```sh
make build/t04-bit-and
./build/t04-bit-and
```

完成标准是函数体遵守题目允许的运算符限制 , 并正确返回测试结果 .

## t05-less-or-equal

题目要求只使用规定的位运算和加法实现 `isLessOrEqual` .
`t05-less-or-equal/main.c` 先区分异号情况 , 同号时再观察补码差值的符号 .
这样可以避免直接计算 `y - x` 时发生溢出 .

```sh
make build/t05-less-or-equal
./build/t05-less-or-equal
```

测试必须覆盖普通比较和 `INT32_MIN` / `INT32_MAX` 边界 .

## 回归检查

```sh
make check
```

最终 32 位验证应使用 SSH 231 上的 GCC multilib :

```sh
make clean
make CC=gcc CFLAGS="-m32 -O2 -std=c11 -Wall -Wextra -Wpedantic"
```
