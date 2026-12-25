# 实验一 实验开发环境和编程实践

本实验从 C 语言层面观察位运算，浮点数误差和 Cache 对程序性能的影响。
每个题目单独放在一个 `tNN-` 目录中。阅读时应按题目顺序进入对应目录，不需要先理解整个实验。

## 环境

从仓库根目录进入实验目录，后续命令均在此执行。整组构建可跳过，单题目标会自行建立输出目录。见 [Makefile](Makefile)。默认 GCC 使用 `-m32 -O2 -std=c11`，链接 `-lm`。

```sh
cd labs/lab01
```

最终验收使用 SSH 服务器上的 32 位 Linux 工具链：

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

## t01-xor-swap · 异或交换

源码：[t01-xor-swap/main.c](t01-xor-swap/main.c)

### 题目

已知 `a=2021` 和 `b=191`，不使用中间变量交换两个变量的值。

### 思路

程序连续使用三次异或：

```text
a = a ^ b
b = a ^ b
a = a ^ b
```

三步之后，`a` 得到原来的 `b`，`b` 得到原来的 `a`。代码还保留了两个指针相同的判断，避免对同一个变量连续异或后变成零。

### 运行

```sh
make build/t01-xor-swap
./build/t01-xor-swap
```

应看到交换前后分别为：

```text
before: a=2021 b=191
after:  a=191 b=2021
```

如果还要观察编译器生成的机器指令：

```sh
objdump -d -Mintel build/t01-xor-swap
```

### 现场演示

把两数写成十六进制：`0x7e5 ^ 0x0bf = 0x75a`。第二次异或消去原来的 b，第三次消去原来的 a，因为 `x ^ x = 0`。指向 `swap_without_temp` 的地址比较：相同地址会在第一步清零，数值相同但地址不同则没问题。

若在 main 中只看到准备打印参数的指令，可能是 `-O2` 预先算出了结果。可另建无优化观察版，查找 xor 和随后的写回，不替代正式产物：

```sh
gcc -m32 -O0 -g -std=c11 t01-xor-swap/main.c -o build/swap-debug
objdump -d -Mintel --disassemble=swap_without_temp build/swap-debug
```

### 完成标准

程序返回值为 `0`，并且 `after` 一行中的两个数已经交换。

## t02-float-error · 普通累加与 Kahan 补偿

源码：[t02-float-error/main.c](t02-float-error/main.c)

### 题目

构造一个浮点数累加误差的例子，再给出一种减小误差的方法。

### 思路

程序把 `1.0` 和许多次 `1.0e-6` 相加。`naive_sum` 直接把每一项加入总和，`kahan_sum` 使用补偿变量记录每次被舍入掉的低位。

### 运行

```sh
make build/t02-float-error
./build/t02-float-error
```

重点观察 `naive` 和 `kahan` 后面的误差。Kahan 累加的误差应明显小于普通累加。

### 现场演示

初值是 1，循环 999999 次，数学结果为 1.999999。`exact` 是 double 参考值。在 [1, 2) 内，单精度相邻值间隔为 2⁻²³，每次想加约 8.39 格，舍入后只前进 8 格。`(next - sum) - value` 估计实际增量与计划增量的差；少加时差为负，下一轮减去它就能补回少加的部分。

指向两行 error：既有 SSH 记录分别为 `0.046325637` 和 `0.000000046`。补偿使误差变小，但最终仍是有限精度的 float。

### 完成标准

程序返回值为 `0`，并且输出中 Kahan 的误差小于普通累加的误差。

## t03-matrix-cache · 循环顺序与缓存

源码：[t03-matrix-cache/main.c](t03-matrix-cache/main.c)

### 题目

实现两个 `1024*1024` 浮点矩阵的乘法，使用不同的循环顺序比较运行效果。

### 思路

程序比较两种写法：

- `ijk`：按 `i-j-k` 顺序计算，访问 `b[k][j]` 时跨行读取。
- `ikj`：按 `i-k-j` 顺序计算，内层循环连续读取 `b[k][j]` 和 `c[i][j]`。

矩阵使用一维数组保存。`ikj` 更容易连续访问内存，通常会更快。

### 快速运行

```sh
make build/t03-matrix-cache
./build/t03-matrix-cache 16
```

`16` 只用于快速检查。题目要求的完整规模不需要传参数：

```sh
./build/t03-matrix-cache
```

输出中的两个 `sample` 应该相同。比较 `ijk` 和 `ikj` 后面的时间，再结合两种内层循环的访问顺序解释差异。

### 现场演示

先确认 `size = 1024x1024`，再看 sample。既有 SSH 记录中两个中心样本都是 `291.819275`。两种写法的乘法次数相同，但内层 k 每加 1，B 的下标增加 n，相邻两次读取跨 1024 × 4 = 4096 字节；内层 j 每加 1 只跨 4 字节，更容易复用同一缓存行。第二次计时前清零 C，因为 ikj 使用 `+=`。

用 ijk 耗时除以 ikj 耗时得到当次加速比。不要用 16 阶矩阵的微秒级差异判断性能。

### 完成标准

两个循环版本打印的中心样本一致（不是全矩阵校验），并且程序能完成 `1024*1024` 矩阵乘法。

## 整体检查

完成逐题阅读后，再使用下面的命令一次性回归：

```sh
make check
```

`make check` 只是汇总检查，不替代上面的逐题步骤。

## 阅读入口

- [../../docs/lab01.md](../../docs/lab01.md)：更详细的逐题解释。
- [./实验一.pdf](./实验一.pdf)：原始实验要求。
