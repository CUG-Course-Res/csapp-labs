# lab01 实现说明

## 题目对应

本实验要求观察异或交换 , 浮点累加误差以及矩阵乘法的循环顺序 . 实现文件分别是 [../labs/lab01/src/swap.c](../labs/lab01/src/swap.c) , [../labs/lab01/src/float_error.c](../labs/lab01/src/float_error.c) 和 [../labs/lab01/src/matrix.c](../labs/lab01/src/matrix.c) .

## 输入 -> 处理 -> 输出

- 固定整数 `2021` 和 `191` -> `xor_swap` 依次执行三次异或 -> 输出交换前后的值 .
- 一百万个浮点数 -> 普通累加和 Kahan 补偿累加 -> 输出精确值 , 两种结果和误差 .
- 两个 `n*n` 浮点矩阵 -> 分别执行 `ijk` 和 `ikj` 循环 -> 输出耗时和一个结果样本 .

`ikj` 把 `b` 的一行连续访问放在最内层 , 通常比 `ijk` 更接近 Cache 友好的访问方式 . 程序默认使用 `1024` , 阅读时可以传入更小的规模 .

## 运行

```sh
make
./build/swap
./build/float_error
./build/matrix 16
```

先用小规模确认逻辑 , 再用默认规模观察性能 . 性能数字受处理器 , 编译选项和系统负载影响 , 不应当把一次运行时间当作固定答案 .
