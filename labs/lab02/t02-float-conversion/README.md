# 2.2 整数和浮点数转一圈还能回来吗？

[原题 2.2](../实验二.pdf) 要求列出六个变量的机器数，判断 `i1` 与 `i2`、`f1` 与 `f2` 是否相等。这里必须先问：看到的是哪一个可执行文件？

## 1. 在源码里分清两条路径

[main.c](main.c) 的第一组是 `i1` 转为 `float ftemp`，再转为 `int32_t i2`。第二组是把十六进制整数常量 `0x987654321` 转为 `float f1`，再经 `int32_t itemp` 转回 `float f2`。题面连续写了两次 `itemp=f1`，源码只写一次。`float_bits` 用 `memcpy` 复制四字节观察编码，不是把数值转成整数。

单精度正规数只有 24 位有效二进制数字。按本机默认的就近舍入，$2^{31}-1$ 距下方的 $2^{31}-128$ 有 127，距上方的 $2^{31}$ 只有 1，故 `ftemp` 舍入到 `2147483648`。另一个常量有九位十六进制数字，是数值转换，不是截取低 32 位。它位于 $[2^{35},2^{36})$，间隔为 $2^{35-23}=4096$，低 12 位 `0x321` 不到半个间隔，所以 `f1` 表示的整数是 `0x987654000`。

**C11 的边界：** 有限浮点数向整数转换时先向零截去小数部分；整数部分超出目标范围就是未定义行为。这里两个输入均大于 `INT32_MAX`。C 不保证任何固定输出，尤其不能用 `i2` 或 `f2` 反推编译器必须做了哪次转换。

## 2. 默认构建：为什么看不见转换指令？

在 [Lab 2](../README.md) 目录执行（服务器 GCC 13.3.0，32 位，默认 `-O2`）：

```sh
make -B build/t02-float-conversion
./build/t02-float-conversion
objdump -M att --no-show-raw-insn --disassemble=main build/t02-float-conversion
```

```asm
107a:	push   $0x7fffffff
107f:	push   $0x7fffffff
108d:	call   1040 <__printf_chk@plt>
1098:	push   $0x7fffffff
109d:	push   $0x7fffffff
10a5:	call   1040 <__printf_chk@plt>
```

AT&T 的 `$` 表示立即数，`push $0x7fffffff` 把这个 32 位值压入栈。前两个 `printf` 各传一个十进制数和一份十六进制编码。各自两个参数都已变成立即数，即直接写在指令中的常量。这里没有在运行时先生成 `ftemp` 再转换的过程。

```asm
10b3:	push   $0x51187654
10b8:	push   $0x42230eca
10bd:	push   $0x80000000
10c5:	call   1040 <__printf_chk@plt>
10d3:	push   $0x4f000000
10d8:	push   $0x41e00000
10dd:	push   $0x0
10e2:	call   1040 <__printf_chk@plt>
```

后两个 `printf` 先压入 `float_bits` 对应的 32 位编码，再压入供 `%a` 打印的 `double` 的高低两半。`float` 作为可变参数会提升为 `double`，所以 `10bd` 的 `0x80000000` 只是这个双精度数的低半部，不是 `itemp`。

默认程序实测：

```text
i1 = 2147483647 bits = 0x7fffffff
i2 = 2147483647 bits = 0x7fffffff
f1 = 0x1.30eca8p+35 bits = 0x51187654
f2 = 0x1p+31 bits = 0x4f000000
```

## 3. 观察构建：让六次存储可见

另建一个文件，不覆盖上面的程序。`-O0` 关闭常规优化，`-g` 提供调试信息；这不会使越界行为变得有定义。

```sh
gcc -m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic t02-float-conversion/main.c -o build/t02-float-conversion-O0
./build/t02-float-conversion-O0
objdump -M att --no-show-raw-insn --disassemble=main build/t02-float-conversion-O0
```

```asm
11f1:	movl   $0x7fffffff,-0x20(%ebp)
11f8:	fildl  -0x20(%ebp)
11fb:	fstps  -0x1c(%ebp)
11fe:	flds   -0x1c(%ebp)
120f:	fldcw  -0x2c(%ebp)
1212:	fistpl -0x18(%ebp)
1215:	fldcw  -0x2a(%ebp)
```

AT&T 中 `movl $0x7fffffff,-0x20(%ebp)` 把左侧立即数写到 `%ebp` 下方 32 字节处。这里 `movl`、`fildl`、`fistpl` 的 `l` 表示 32 位整数，`flds` 和 `fstps` 的 `s` 表示单精度浮点数。

`fildl` 把整数 `i1` 读到 x87 浮点运算单元，`fstps` 写成四字节单精度 `ftemp`，舍入就在这里发生。`flds` 再读入它，`fldcw` 临时选择向零截断，`fistpl` 尝试写整数 `i2`，随后恢复控制字。

```asm
1218:	flds   -0x1f70(%ebx)
121e:	fstps  -0x14(%ebp)
1221:	flds   -0x14(%ebp)
1227:	fistpl -0x10(%ebp)
122d:	fildl  -0x10(%ebp)
1230:	fstps  -0xc(%ebp)
```

第二组的 `flds -0x1f70(%ebx)` 从 `%ebx` 相对寻址的位置读入已转换好的浮点常量，写到 `f1`。第二次 `fistpl` 写 `itemp`，最后两条把它作为有符号整数读回，保存为 `f2`。

## 4. 用 GDB 核对六个机器数

在第一条打印语句前停下，此时 `f2` 已写入。

```sh
gdb -q -batch -ex 'b main.c:31' -ex run -ex 'x/6xw &i1' -ex 'info float' build/t02-float-conversion-O0
```

```text
0xffffdab8: 0x7fffffff  0x4f000000  0x80000000  0x51187654
0xffffdac8: 0x80000000  0xcf000000
Status Word:         0x0021   IE             PE
Control Word:        0x037f   IM DM ZM OM UM PM
```

`x/6xw` 从指定地址按十六进制读取六个四字节字。只有结合上面的存储偏移，才能确认这次六个位置连续。`IE` 表示发生过无效操作，`IM` 表示该异常被屏蔽。本次 x87 两次越界整数存储都写入了 `0x80000000`，再按整数读回就是 $-2^{31}$。

| 变量 | 相对 `%ebp` | `-O0` 实读 | `-O2` 可确认的参数或限制 |
|---|---|---|---|
| i1 | -0x20 | `0x7fffffff` | `0x7fffffff` |
| ftemp | -0x1c | `0x4f000000` | 未单独存储；按就近舍入推导为 `0x4f000000` |
| i2 | -0x18 | `0x80000000` | `0x7fffffff` |
| f1 | -0x14 | `0x51187654` | `0x51187654` |
| itemp | -0x10 | `0x80000000` | 未单独存储，无可确认的位模式 |
| f2 | -0x0c | `0xcf000000` | `0x4f000000` |

## 5. 回答原题

观察版实际输出为：

```text
i1 = 2147483647 bits = 0x7fffffff
i2 = -2147483648 bits = 0x80000000
f1 = 0x1.30eca8p+35 bits = 0x51187654
f2 = -0x1p+31 bits = 0xcf000000
```

本次 `-O2` 中 `i1 == i2`，`-O0` 中二者不同；两版的 `f1` 和 `f2` 都不同。两版结果只能描述各自的二进制，不能总结成 C 的越界转换规则。
