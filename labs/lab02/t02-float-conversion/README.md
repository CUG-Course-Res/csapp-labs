# 2.2 整数与浮点数往返转换后，数值还相同吗？

[原题 2.2](../实验二.pdf) 问：运行过程中六个变量的机器数分别是什么？`i1` 和 `i2` 是否相同？`f1` 和 `f2` 呢？请用反汇编解释。[main.c](main.c) 只整理了缩进和弯引号，保留了连续两行 `itemp=f1;`。程序只打印四个数，另外两个需要从指令和内存确认。

从仓库根目录进入 [Lab 2](../README.md)，在服务器执行：

```sh
cd labs/lab02
make -B build/t02-float-conversion
./build/t02-float-conversion
```

Makefile 将 `t02-float-conversion/main.c` 直接编译成 `build/t02-float-conversion`。本次使用 Ubuntu GCC 13.3.0，实际编译命令和程序输出分别为：

```sh
gcc -m32 -std=c11 -Wall -Wextra -Wpedantic -O0 -g -fno-omit-frame-pointer t02-float-conversion/main.c -o build/t02-float-conversion
```

```text
i1=2147483647, i2=-2147483648, f1=40926265344.000000, f2=-2147483648.000000
```

**这次两对都不相等。** 两个正数经过转换后竟然都出现了负值。要判断是在哪一步变的，先对刚运行的文件反汇编。下面所有指令和 GDB 数据都来自这个文件。

```sh
objdump -M att --no-show-raw-insn --disassemble=main build/t02-float-conversion
```

## 1. 先找两条初始化语句

```asm
11a9: movl   $0x7fffffff,-0x20(%ebp)
11b0: flds   -0x1fb4(%eax)
11b6: fstps  -0x1c(%ebp)
```

`%ebp` 是当前栈帧的定位基准。第一条把立即数 `0x7fffffff` 写到基准以下 32 字节处，这就是 `i1`。后两条使用 x87 浮点运算单元：`flds` 读取单精度数放到浮点寄存器栈顶，`fstps` 以单精度写出并弹出栈顶。因此 `-0x1c(%ebp)` 是 `f1` 的位置。

为什么看不到 `0x987654321`？在 `float f1=0x987654321;` 中，这是一个整数常量，要按**数值**转换，不能截取低 32 位当作浮点编码。编译器已经把转换后的常量放进只读数据节。回看 `main` 中初始化前的两条指令：

```asm
119f: call   1234 <__x86.get_pc_thunk.ax>
11a4: add    $0x2e34,%eax
```

和 [2.1](../t01-integer-output/) 的取址方法相同，这次用的是 `%eax`。省去共同的加载偏移，常量地址是 `0x11a4 + 0x2e34 - 0x1fb4 = 0x2024`。查看这个位置：

```sh
objdump -s -j .rodata build/t02-float-conversion
```

```text
 2020 25660a00 54761851                    %f..Tv.Q
```

从 `0x2024` 开始是 `54 76 18 51`。IA-32 按小端序存储，低字节在前，合起来是 `0x51187654`。这就是 `f1` 的单精度编码。单精度正规数有 24 位有效二进制数字，原数位于 $[2^{35},2^{36})$，相邻可表示数相差 $2^{35-23}=4096$。低 12 位 `0x321` 不足半个间隔，按就近舍入得到 `0x987654000`，即输出的 40926265344。

## 2. 跟踪 `ftemp=i1; i2=ftemp;`

```asm
11b9: fildl  -0x20(%ebp)
11bc: fstps  -0x18(%ebp)
11bf: flds   -0x18(%ebp)
```

`fildl` 按 32 位有符号整数读取 `i1`，`fstps` 把它存成四字节 `float`。关键是这次写回：$2^{31}-1$ 两边最近的单精度数是 $2^{31}-128$ 和 $2^{31}$，距离分别为 127 和 1。因此 `ftemp` 舍入到 2147483648，编码为 `0x4f000000`。`flds` 再读到的已经不是原整数。

```asm
11c2: fnstcw -0x2a(%ebp)
11c5: movzwl -0x2a(%ebp),%edx
11c9: or     $0xc,%dh
11cc: mov    %dx,-0x2c(%ebp)
11d0: fldcw  -0x2c(%ebp)
11d3: fistpl -0x14(%ebp)
11d6: fldcw  -0x2a(%ebp)
```

控制字是设置 x87 舍入方式等行为的 16 位数据。前四条保存原设置，修改副本中的舍入位。`fldcw` 临时选择向零截断，`fistpl` 尝试把浮点栈顶存为 32 位整数 `i2`，最后恢复原设置。

**向零截断不能解决越界。** 2147483648 本来就没有小数部分，仍比 `INT_MAX` 大 1。C11 对有限浮点数转整数的规定是：如果截断后的整数部分不能由目标类型表示，行为未定义。不能根据 C 语言断言它一定变成最小整数。

## 3. 为什么 `f2` 也变成了负数？

```asm
11d9: flds   -0x1c(%ebp)
11dc: fldcw  -0x2c(%ebp)
11df: fistpl -0x10(%ebp)
11e2: fldcw  -0x2a(%ebp)
11e5: flds   -0x1c(%ebp)
11e8: fldcw  -0x2c(%ebp)
11eb: fistpl -0x10(%ebp)
11ee: fldcw  -0x2a(%ebp)
11f1: fildl  -0x10(%ebp)
11f4: fstps  -0xc(%ebp)
```

`11df` 和 `11eb` 两次写入同一个位置，正对应题面的两次 `itemp=f1;`。两次读的都是 `f1`，第二次并没有使用第一次的结果。40926265344 同样超出 32 位有符号整数范围。最后 `fildl` 从 `itemp` 读回整数，`fstps` 写成 `f2`。要知道这次越界后实际写入了什么，需要看内存。

## 4. 在打印前核对六个机器数

`-O0` 和 `-g` 便于观察，但不会让未定义行为变得有定义。用 GDB 停在第 12 行 `printf` 前，此时六个变量都已写入：

```sh
gdb -q -batch -ex 'set disassembly-flavor att' -ex 'break main.c:12' -ex run -ex 'x/6xw &i1' -ex 'info float' -ex continue build/t02-float-conversion
```

```text
0xffffdab8: 0x7fffffff  0x51187654  0x4f000000  0x80000000
0xffffdac8: 0x80000000  0xcf000000
Status Word:         0x0021   IE             PE
Control Word:        0x037f   IM DM ZM OM UM PM
```

`x/6xw` 从 `&i1` 开始按十六进制读六个四字节字。按上面每条存储指令的目标地址配对，不能按 C 声明顺序猜：

| 本次栈位置 | 变量 | 机器数 | 实际数值 |
|---|---|---|---:|
| `-0x20(%ebp)` | i1 | `0x7fffffff` | 2147483647 |
| `-0x1c(%ebp)` | f1 | `0x51187654` | 40926265344 |
| `-0x18(%ebp)` | ftemp | `0x4f000000` | 2147483648 |
| `-0x14(%ebp)` | i2 | `0x80000000` | -2147483648 |
| `-0x10(%ebp)` | itemp | `0x80000000` | -2147483648 |
| `-0xc(%ebp)` | f2 | `0xcf000000` | -2147483648 |

`IE` 表明发生过无效操作，`IM` 表明这种异常被屏蔽。本次 x87 越界存储给出了整数无效结果 `0x80000000`，按补码读就是 $-2^{31}$。这个数恰好能用单精度精确表示，因而 `f2` 与 `itemp` 数值相同，编码却不同。至此就能解释开头的两对输出；换编译器或优化设置后，不能要求程序重现这个结果。
