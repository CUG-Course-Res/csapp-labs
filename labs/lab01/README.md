# 实验一 实验开发环境和编程实践

从三段 C 程序观察位运算、舍入误差和缓存局部性。

[实验题目](实验一.pdf) · [构建规则](Makefile)

## Quick Start

在本实验目录按题选择一条命令，直接运行已有程序。

1. 异或交换

```sh
./build/t01-xor-swap
```

2. 普通累加与 Kahan 补偿

```sh
./build/t02-float-error
```

3. 循环顺序与缓存

```sh
./build/t03-matrix-cache
```

## 题解概览

1. 三次异或交换 `2021` 和 `191`，不借助第三个整数。 [源码](t01-xor-swap/) · [推导](details/t01-xor-swap.md)

2. 从 `1.0` 开始累加 999999 个百万分之一，比较普通求和与 Kahan 补偿求和。 [源码](t02-float-error/) · [推导](details/t02-float-error.md)

3. 计算两个 1024 阶矩阵的乘积，把 B 的访问步长从 4096 字节缩短到 4 字节。 [源码](t03-matrix-cache/) · [推导](details/t03-matrix-cache.md)
