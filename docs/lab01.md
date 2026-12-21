# lab01 实现说明

lab01 从 C 语言程序出发 , 分别观察异或交换 , 浮点累加误差和矩阵乘法的缓存访问 .
每一题都对应 `labs/lab01/` 下的一个 `tNN-` 目录 .

## t01-xor-swap

题目要求在不使用中间变量的情况下交换两个整数 .
`t01-xor-swap/main.c` 使用三次异或完成交换 , 并在两个指针相同时提前返回 , 避免同一地址被异或成零 .

```sh
cd labs/lab01
make build/t01-xor-swap
./build/t01-xor-swap
```

输入是固定的 `2021` 和 `191` , 输出应显示交换前后的值 .
可以使用 `objdump -d -Mintel build/t01-xor-swap` 对照 C 语句和机器指令 .

## t02-float-error

题目要求构造浮点累加误差 , 再给出一种减小误差的方法 .
`t02-float-error/main.c` 比较直接累加和 Kahan 补偿累加 .
直接累加会不断丢失低位 , Kahan 累加使用补偿变量保存被舍入的部分 .

```sh
make build/t02-float-error
./build/t02-float-error
```

重点不是某一次运行的绝对时间 , 而是比较两种方法的误差大小 .
程序返回值为 `0` 表示 Kahan 误差小于直接累加误差 .

## t03-matrix-cache

题目要求实现两个 `n*n` 浮点矩阵的乘法 , 比较 `ijk` 和 `ikj` 两种循环顺序 .
`t03-matrix-cache/main.c` 使用一维数组保存矩阵 , 便于直接观察行优先存储下的访问顺序 .

```sh
make build/t03-matrix-cache
./build/t03-matrix-cache 16
./build/t03-matrix-cache
```

小规模参数用于快速确认逻辑 , 不代表题目的完整规模 .
`ikj` 把连续访问放在内层 , 通常更接近缓存友好的访问方式 .
两个版本的样本结果必须一致 , 时间差异则受编译选项和机器负载影响 .

## 回归检查

```sh
make check
```

回归检查只负责确认三个程序能够构建并通过基本断言 , 不替代逐题阅读和性能分析 .
