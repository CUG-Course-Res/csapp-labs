# 实验一 实验开发环境和编程实践

本实验从 C 语言层面观察位运算 , 浮点数误差和 Cache 对程序性能的影响 .
每个题目单独放在一个 `tNN-` 目录中 . 阅读时应按题目顺序进入对应目录 , 不需要先理解整个实验 .

## 环境

从仓库根目录进入实验目录，后续命令均在此执行。整组构建可跳过，单题目标会自行建立输出目录。见 [Makefile](Makefile)。默认 GCC 使用 `-m32 -O2 -std=c11`，链接 `-lm`。

```sh
cd labs/lab01
```

最终验收使用 SSH 231 上的 32 位 Linux 工具链 :

```sh
make clean
make
```

环境验收：以下命令应显示 GCC 版本、ELF32 和 Intel 80386，并能在 GDB 中停到 main。只做单题时可跳过这组检查。

```sh
gcc --version
readelf -h build/t01-xor-swap
gdb -batch -ex 'break main' -ex run build/t01-xor-swap
```

## t01-xor-swap

源码：[t01-xor-swap/main.c](t01-xor-swap/main.c)

### 题目

已知 `a=2021` 和 `b=191` , 不使用中间变量交换两个变量的值 .

### 思路

程序连续使用三次异或 :

```text
a = a ^ b
b = a ^ b
a = a ^ b
```

三步之后 , `a` 得到原来的 `b` , `b` 得到原来的 `a` . 代码还保留了两个指针相同的判断 , 避免对同一个变量连续异或后变成零 .

### 运行

```sh
make build/t01-xor-swap
./build/t01-xor-swap
```

应看到交换前后分别为 :

```text
before: a=2021 b=191
after:  a=191 b=2021
```

如果还要观察编译器生成的机器指令 :

```sh
objdump -d -Mintel build/t01-xor-swap
```

### 完成标准

程序返回值为 `0` , 并且 `after` 一行中的两个数已经交换 .

## t02-float-error

源码：[t02-float-error/main.c](t02-float-error/main.c)

### 题目

构造一个浮点数累加误差的例子 , 再给出一种减小误差的方法 .

### 思路

程序把 `1.0` 和许多次 `1.0e-6` 相加 . `naive_sum` 直接把每一项加入总和 , `kahan_sum` 使用补偿变量记录每次被舍入掉的低位 .

### 运行

```sh
make build/t02-float-error
./build/t02-float-error
```

重点观察 `naive` 和 `kahan` 后面的误差 . Kahan 累加的误差应明显小于普通累加 .

### 完成标准

程序返回值为 `0` , 并且输出中 Kahan 的误差小于普通累加的误差 .

## t03-matrix-cache

源码：[t03-matrix-cache/main.c](t03-matrix-cache/main.c)

### 题目

实现两个 `1024*1024` 浮点矩阵的乘法 , 使用不同的循环顺序比较运行效果 .

### 思路

程序比较两种写法 :

- `ijk` : 按 `i-j-k` 顺序计算 , 访问 `b[k][j]` 时跨行读取 .
- `ikj` : 按 `i-k-j` 顺序计算 , 内层循环连续读取 `b[k][j]` 和 `c[i][j]` .

矩阵使用一维数组保存 . `ikj` 更容易连续访问内存 , 通常会更快 .

### 快速运行

```sh
make build/t03-matrix-cache
./build/t03-matrix-cache 16
```

`16` 只用于快速检查 . 题目要求的完整规模不需要传参数 :

```sh
./build/t03-matrix-cache
```

输出中的两个 `sample` 应该相同 . 比较 `ijk` 和 `ikj` 后面的时间 , 再结合两种内层循环的访问顺序解释差异 .

### 完成标准

两个循环版本打印的中心样本一致（不是全矩阵校验） , 并且程序能完成 `1024*1024` 矩阵乘法 .

## 整体检查

完成逐题阅读后 , 再使用下面的命令一次性回归 :

```sh
make check
```

`make check` 只是汇总检查 , 不替代上面的逐题步骤 .

## 阅读入口

- [../../docs/lab01.md](../../docs/lab01.md) : 更详细的逐题解释 .
- [./实验一.pdf](./实验一.pdf) : 原始实验要求 .
