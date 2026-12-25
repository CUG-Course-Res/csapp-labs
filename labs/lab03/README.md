# 实验三 程序的机器级表示

比较函数内外的变量变化，再观察局部数组的容量限制。

[实验题目](实验三.pdf) · [构建规则](Makefile)

## Quick Start

在本实验目录按题选择一条命令，直接运行已有程序。

1. 传值与传地址

```sh
./build/t01-calls
```

2. 栈帧与越界风险

```sh
./build/t02-stack-and-control-flow/bug hello
```

## 题解概览

1. 交换 `15` 和 `22`，比较传入整数与传入地址的结果。 [源码](t01-calls/) · [推导](details/t01-calls.md)

2. 用 `hello` 观察字符串复制与回显，分析 `buffer[16]` 的容量。 [源码](t02-stack-and-control-flow/) · [推导](details/t02-stack-and-control-flow.md)
