# 实验一 实验开发环境和编程实践

本实验用于搭建和熟悉课程实验环境 , 并从 C 语言层面观察位运算 , 浮点数误差和 Cache 对程序性能的影响 .

## 实验内容

1. 安装并使用 Linux 实验环境以及 `gcc` , `gdb` 和 `objdump` 等工具 .
2. 不使用中间变量交换 `a=2021` 和 `b=191` , 并分析程序的反汇编结果 .
3. 构造浮点数运算误差示例 , 分析误差来源并给出解决方案 .
4. 实现两个 `1024*1024` 浮点矩阵的乘法 , 比较不同循环顺序的运行效果并分析原因 .

## 实现文件

- [./Makefile](./Makefile) : 编译 `src/` 下的三个程序 .
- [./src/swap.c](./src/swap.c) : 使用异或运算交换两个整数 .
- [./src/float_error.c](./src/float_error.c) : 比较普通累加和 Kahan 累加 .
- [./src/matrix.c](./src/matrix.c) : 比较 `ijk` 和 `ikj` 两种矩阵乘法循环顺序 .
- [./examples/](./examples/) : 课程原有的浮点累加示例 .

## 运行

```sh
make
./build/swap
./build/float_error
./build/matrix 16
```

`matrix` 默认使用 `1024*1024` 矩阵 . 阅读和冒烟检查时可以传入较小的规模 , 例如 `16` .

## 阅读入口

- [../../docs/lab01.md](../../docs/lab01.md) : 从题目要求到实现思路的说明 .
- [./实验一.pdf](./实验一.pdf) : 原始实验要求 .
