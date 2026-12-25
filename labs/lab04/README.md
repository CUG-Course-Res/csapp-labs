# 实验四 二进制程序逆向工程

从字符串比较、分支和数据结构推导 `bomb` 接受的七行输入。

[实验题目](实验四.pdf) · [构建规则](Makefile)

## Quick Start

在本实验目录运行全部七个阶段：

```sh
./materials/bomb < build/phase0-6.txt
```

## 题解概览

1. phase0 比较完整字符串。 [源码](t01-phase0-string/) · [推导](details/t01-phase0-string.md)

2. phase1 读取双精度数的低、高两个字。 [源码](t02-phase1-float/) · [推导](details/t02-phase1-float.md)

3. phase2 从 134 开始依次减去奇数。 [源码](t03-phase2-loop/) · [推导](details/t03-phase2-loop.md)

4. phase3 用首数选择跳转表分支。 [源码](t04-phase3-switch/) · [推导](details/t04-phase3-switch.md)

5. phase4 递归求区间最大值。 [源码](t05-phase4-arithmetic/) · [推导](details/t05-phase4-arithmetic.md)

6. phase5 沿下标查表并累计。 [源码](t06-phase5-chain/) · [推导](details/t06-phase5-chain.md)

7. phase6 按节点值重排链表。 [源码](t07-phase6-arguments/) · [推导](details/t07-phase6-arguments.md)
