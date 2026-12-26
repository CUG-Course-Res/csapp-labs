# 2.2 浮点数表示 phase1（必做）：两个整数怎样表示一个 double？

[实验四 2.2](../实验四.pdf) 指定的是随题程序的 phase1。这一关先把输入行解析成两个十进制整数，再把它们与一个 `double` 的八个字节做比较。下面的地址、寄存器和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 看 phase_1 用什么值作比较

[主程序](../materials/bomb.c)第 80–81 行把一行文本的地址传给 `phase_1`，与 phase0 相同：

```c
input = read_line();
if( phase_1(input) ) {
```

`main` 中，这次调用返回非零就会打印地址 `0x804a0d4` 处的 `"Phase 1 defused. How about the next one?"`。真正的比较发生在 `phase_1` 里：

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_1 materials/bomb
```

```asm
08049484 <phase_1>:
...
 804948a: movl   $0x97684a1,-0xc(%ebp)
 8049491: fildl  -0xc(%ebp)
 8049494: fstpl  -0x18(%ebp)
 8049497: lea    -0x20(%ebp),%eax
 804949a: push   %eax
 804949b: lea    -0x1c(%ebp),%eax
 804949e: push   %eax
 804949f: push   $0x804a20f
 80494a4: push   0x8(%ebp)
 80494a7: call   80490d0 <__isoc99_sscanf@plt>
...
```

三段代码分别留下一个整数常量、一个 `double` 和两个待填的整数槽。继续看它们怎样相撞。

## 整数怎样变成 -0x18 处的 double

`movl` 把 `0x097684A1` 写入 `-0xc(%ebp)`，对应十进制 158762145。后两条不是普通赋值：

- `fildl` 从内存读入 32 位有符号整数，按数值转换后压入 x87 浮点栈；
- `fstpl` 把栈顶的浮点数写成 64 位 `double` 并弹出，存到 `-0x18(%ebp)` 开始的八个字节。

因此 `-0x18(%ebp)` 里是 **158762145 的双精度编码**，不是 `0x097684A1` 的四个原始字节。158762145 小于 $2^{53}$，转换没有舍入。

## sscanf 填的是哪两个槽

四条 `push` 按从右向左的顺序组成 `sscanf(input, "%d %d", &a, &b)`：

```c
sscanf(input, "%d %d", &a, &b);
```

格式串的地址 `0x804a20f` 位于只读数据节：

```text
 804a200 49492063 68617261 63746572 732e0025  II characters..%
 804a210 64202564 00000000 d3950408 dc950408  d %d............
```

从 `0x804a20f` 起是 `25 64 20 25 64 00`，即 `"%d %d"`。`a` 在 `-0x1c(%ebp)`，`b` 在 `-0x20(%ebp)`。`sscanf` 返回成功填入的项数；`cmp $0x2,%eax` 后若不是 2 就调用 `explode_bomb` 并返回 0。所以要在一行里给出两个能解析的十进制整数。

## 低字先比，高字后比

读到两个整数后，下面两组指令各读 `double` 的一个四字节字：

```asm
 80494c0: lea    -0x18(%ebp),%eax
 80494c3: mov    (%eax),%edx
 80494c5: mov    -0x1c(%ebp),%eax
 80494c8: cmp    %eax,%edx
 80494ca: jne    80494db <phase_1+0x57>
...
 80494cc: lea    -0x18(%ebp),%eax
 80494cf: add    $0x4,%eax
 80494d2: mov    (%eax),%edx
 80494d4: mov    -0x20(%ebp),%eax
 80494d7: cmp    %eax,%edx
 80494d9: je     80494e7 <phase_1+0x63>
```

IA-32 按小端序存多字节数：`-0x18` 开头的四字节是低 32 位，`-0x14` 开头的四字节是高 32 位。第一次比较要求它与 `a` 相等，第二次要求与 `b` 相等；两次都过才把 `%eax` 设为 1。所以答案按**低字在前、高字在后**排列。

## 158762145 的双精度编码是什么

先把常数写成十六进制浮点：

```text
158762145 = 0x097684A1 = 0x1.2ED0942000000p+27
```

`0x1.2ED0942p+27` 是 C 的十六进制浮点写法。IEEE 754 双精度有 1 位符号、11 位阶码和 52 位尾数字段：

| 字段 | 值 | 位数 |
|---|---:|---:|
| 符号 `S` | 0（正数） | 1 |
| 阶码 `E` | $1023+27=1050=0x41A$ | 11 |
| 尾数字段 | `0x2ED0942000000` | 52 |

按“符号、阶码、尾数”的顺序拼起来：

```text
0 10000011010 0010111011010000100101000010000000000000000000000000
= 0x41A2ED0942000000
```

拆成两个 32 位字：

| 位置 | 十六进制 | 十进制 |
|---|---:|---:|
| 低 32 位（`-0x18` 开头） | `0x42000000` | 1107296256 |
| 高 32 位（`-0x14` 开头） | `0x41A2ED09` | 1101196553 |

这两个数的顺序由前面的比较指令决定，因此本关的答案行是：

```text
1107296256 1101196553
```

[phase1 的解题脚本](solve.py) 直接用 Python 的 `float` 和 `struct.pack("<d", ...)` 生成这八个字节，再按小端读出 `low_word`、`high_word`；Python 的 `float` 就是 C 的 `double`，与 `fildl`、`fstpl` 得到同一份编码。

## 在 GDB 里核对这八个字节

```gdb
set pagination off
break *0x8049497
run build/phase0-6.txt
p/d *(int*)($ebp-0xc)
p *(double*)($ebp-0x18)
x/2wx $ebp-0x18
break *0x80494ac
continue
p $eax
x/wd $ebp-0x1c
x/wd $ebp-0x20
continue
```

```text
Breakpoint 1, 0x08049497 in phase_1 ()
$1 = 158762145
$2 = 158762145
0xffffdae0:	0x42000000	0x41a2ed09
Breakpoint 2, 0x080494ac in phase_1 ()
$3 = 2
0xffffdadc:	1107296256
0xffffdad8:	1101196553
```

第一处断点在 `fstpl` 之后，`-0xc` 的整数与 `-0x18` 的 `double`（GDB 的 `158762145` 表示同一个值）以及内存里的两个字一起出现：`0x42000000`、`0x41a2ed09`。第二处断点在 `sscanf` 返回后，`%eax = 2` 表示填入两项，两个槽里的十进制值正好对应低字和高字。继续运行后，若输入行正确，`main` 会打印 `Phase 1 defused. How about the next one?`。

## 拿原程序验证，再看一个反例

```sh
make -B build/phase0-6.txt
cat build/t02-phase1.txt
./materials/bomb build/phase0-6.txt
```

第二行应显示 `1107296256 1101196553`；完整运行在 phase1 后出现 `Phase 1 defused. How about the next one?`。把第二行改成 `1107296257`，保留其余六行：

```sh
sed '2s/^1107296256/1107296257/' build/phase0-6.txt > /tmp/lab04-phase1-wrong.txt
./materials/bomb /tmp/lab04-phase1-wrong.txt
```

这时 phase0 仍通过，phase1 在第一次字比较时调用 `explode_bomb`，打印 `BOOM!!!`，程序继续处理后五阶段。退出状态仍为 0，所以判断依据仍是阶段消息。

## 为什么输入格式也要注意

题面“实验结果提交”的注意 2 要求：多个数字用**一个空格**分隔，每个数按十进制书写，前面不能有正号，首尾不能有其它字符。这里提交的是 `1107296256 1101196553`，共 21 个字符。`sscanf` 的 `%d %d` 自己会容忍空白和多种数字写法，它只检查是否解析出两项；因此能过这一关的文本不一定符合填空题的规范答案，提交时按题面写。

这一关把输入行拆成两个十进制整数的答案，是因为 `phase_1` 把它们当作 `double` 的低字和高字来比。下一关 [phase2](../t03-phase2-loop/README.md) 把输入从两个数扩到九个，并改用循环检查相邻项。

[源码](solve.py) · [补充说明](../details/t02-phase1-float.md) · [上题](../t01-phase0-string/README.md) · [实验目录](../README.md)
