# 2.2 浮点数表示 phase1（必做）

[实验四 2.2](../实验四.pdf) 指定的是随题程序的 phase1。与 phase0 接收一条固定字符串不同，这一关先把输入行解析成两个十进制整数，再把它们与一个 `double` 的八个字节逐个比较。下面的反汇编、寄存器和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 入口同样只传一个地址

[主程序](../materials/bomb.c)第 80–81 行与 phase0 的写法相同：

```c
input = read_line();
if( phase_1(input) ) {
```

`main` 中对应的指令是：

```asm
8049320: call   8049d86 <read_line>
8049325: mov    %eax,-0xc(%ebp)
8049328: sub    $0xc,%esp
804932b: push   -0xc(%ebp)
804932e: call   8049484 <phase_1>
8049333: add    $0x10,%esp
8049336: test   %eax,%eax
8049338: je     804934f <main+0x11d>
804933a: call   8049ef2 <phase_defused>
804933f: sub    $0xc,%esp
8049342: push   $0x804a0d4
8049347: call   8049090 <puts@plt>
804934c: add    $0x10,%esp
```

`phase_1` 收到的仍然只是这一行的首地址，没有另传整数或浮点数。返回值为非零时，`main` 会打印地址 `0x804a0d4` 处的 `"Phase 1 defused. How about the next one?"`。因此，输入中的数字怎样变成整数、整数又怎样与浮点数产生关系，都要在 `phase_1` 内部找。

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_1 materials/bomb
```

```asm
08049484 <phase_1>:
 8049484: push   %ebp
 8049485: mov    %esp,%ebp
 8049487: sub    $0x28,%esp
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
 80494ac: add    $0x10,%esp
 80494af: cmp    $0x2,%eax
 80494b2: je     80494c0 <phase_1+0x3c>
 80494b4: call   8049ec9 <explode_bomb>
 80494b9: mov    $0x0,%eax
 80494be: jmp    80494ec <phase_1+0x68>
 80494c0: lea    -0x18(%ebp),%eax
 80494c3: mov    (%eax),%edx
 80494c5: mov    -0x1c(%ebp),%eax
 80494c8: cmp    %eax,%edx
 80494ca: jne    80494db <phase_1+0x57>
 80494cc: lea    -0x18(%ebp),%eax
 80494cf: add    $0x4,%eax
 80494d2: mov    (%eax),%edx
 80494d4: mov    -0x20(%ebp),%eax
 80494d7: cmp    %eax,%edx
 80494d9: je     80494e7 <phase_1+0x63>
 80494db: call   8049ec9 <explode_bomb>
 80494e0: mov    $0x0,%eax
 80494e5: jmp    80494ec <phase_1+0x68>
 80494e7: mov    $0x1,%eax
 80494ec: leave
 80494ed: ret
```

这段指令可以分成三步：先造出一个 `double`，再把输入解析成两个 `int`，最后比较从内存读出的两个 32 位字。

## 第一步：把 0x097684A1 变成 double

```asm
804948a: movl   $0x97684a1,-0xc(%ebp)
8049491: fildl  -0xc(%ebp)
8049494: fstpl  -0x18(%ebp)
```

`movl` 把 32 位立即数 `0x097684A1` 写入 `-0xc(%ebp)`，它的十进制值是 158762145。接下来的两条不是普通的数据传送：

- `fildl` 从内存读入一个 32 位有符号整数，把它按数值转换成扩展精度浮点数，压入 x87 浮点寄存器栈。
- `fstpl` 把栈顶的浮点数写成 64 位 `double` 并弹出，目标是 `-0x18(%ebp)`，共占 `-0x18` 到 `-0x11` 八个字节。

所以这里存下来的不是 `0x097684A1` 的四个字节，而是 **158762145 这个数的双精度编码**。158762145 小于 $2^{53}$，转换成 `double` 时没有舍入。

## 第二步：用 `%d %d` 读取两个十进制整数

`sscanf` 的四个实参按从右到左的顺序压栈。上面的指令先压入 `lea -0x20(%ebp)`，再压入 `lea -0x1c(%ebp)`，然后是格式串和输入行。因此它等价于：

```c
sscanf(input, "%d %d", &a, &b);
```

其中 `a` 位于 `-0x1c(%ebp)`，`b` 位于 `-0x20(%ebp)`。格式串的地址 `0x804a20f` 可以从只读数据节核对：

```sh
objdump -s -j .rodata materials/bomb
```

```text
 804a200 49492063 68617261 63746572 732e0025  II characters..%
 804a210 64202564 00000000 d3950408 dc950408  d %d............
```

`0x804a20f` 处的字节是 `25 64 20 25 64 00`，即 `"%d %d"`。`sscanf` 的返回值是成功填入的项数；`cmp $0x2,%eax` 后若不是 2 就调用 `explode_bomb` 并返回 0。输入行至少要能解析出两个十进制整数。

## 第三步：低字对第一个整数，高字对第二个整数

读到两个整数后，指令分两次比较 `double` 的两个 32 位字：

| 汇编 | 读取的内容 | 与之比较 |
|---|---|---|
| `80494c0`–`80494c8` | `-0x18(%ebp)` 的第一个四字节，`%edx` | `-0x1c(%ebp)` 的第一个整数 |
| `80494cc`–`80494d7` | `-0x18(%ebp)+4` 的四字节，`%edx` | `-0x20(%ebp)` 的第二个整数 |

IA-32 按小端序存放多字节数，`-0x18(%ebp)` 开头的四字节是 `double` 的**低 32 位**，后面四字节是**高 32 位**。`cmp %eax,%edx` 做的是 `%edx - %eax`，相等时零标志为 1。第一次比较不相等就跳到 `explode_bomb`；第二次比较相等才执行到 `0x80494e7`，把 `%eax` 设为 1 后返回。因此，要输入的两个十进制整数就是双精度编码的低字和高字，顺序不能颠倒。

## 158762145.0 的双精度编码

先把十进制常数写成编程时常用的十六进制：

```text
158762145 = 0x097684A1
          = 0x1.2ED0942000000p+27
```

`0x1.2ED0942p+27` 是 C 的十六进制浮点写法，指数是 $2^{27}$。IEEE 754 双精度数有 1 位符号、11 位阶码和 52 位尾数字段：

| 字段 | 值 | 位数 |
|---|---|---:|
| 符号 `S` | 0（正数） | 1 |
| 阶码 `E` | $1023+27=1050=0x41A$ | 11 |
| 尾数字段（`M-1`） | `0x2ED0942000000` | 52 |

把它们按“符号、阶码、小数位”的顺序拼起来，就是：

```text
0 10000011010 0010111011010000100101000010000000000000000000000000
= 0x41A2ED0942000000
```

把它拆成两个 32 位字：

| 位置 | 十六进制 | 十进制 |
|---|---:|---:|
| 低 32 位（`-0x18` 开头） | `0x42000000` | 1107296256 |
| 高 32 位（`-0x14` 开头） | `0x41A2ED09` | 1101196553 |

这两个十进制数按低字在前、高字在后写出，就是本关的输入行：

```text
1107296256 1101196553
```

[phase1 的解题脚本](solve.py)把它们变成同样的字符串：它先取 `float(0x097684A1)`，用 `struct.pack("<d", ...)` 写出双精度编码，再用 `struct.unpack("<II", ...)` 按小端顺序读出低字和高字，最后分别转成十进制。`float` 在 Python 中就是 C 的 `double`，所以这里和 `fildl`/`fstpl` 产生的是同一个 64 位编码。

```sh
python3 t02-phase1-float/solve.py
```

```text
1107296256 1101196553
```

## 用 GDB 读出这几个字

下面是在同一次构建上运行 `gdb -q materials/bomb` 后输入的命令。第一处断点设在 `fstpl` 之后，第二处设在 `sscanf` 返回之后，第三处设在成功分支之前：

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
break *0x80494e7
continue
si
p $eax
continue
```

这次运行的关键输出为：

```text
Breakpoint 1, 0x08049497 in phase_1 ()
$1 = 158762145
$2 = 158762145
0xffffdae0:	0x42000000	0x41a2ed09
Breakpoint 2, 0x080494ac in phase_1 ()
$3 = 2
0xffffdadc:	1107296256
0xffffdad8:	1101196553
Breakpoint 3, 0x080494e7 in phase_1 ()
0x080494ec in phase_1 ()
$4 = 1
```

第一组输出说明 `-0xc(%ebp)` 中的整数和 `-0x18(%ebp)` 中的双精度数值都是 158762145，而它占据的两个字按内存顺序正是 `0x42000000`、`0x41a2ed09`。第二组输出说明 `sscanf` 填入了两个整数，它们分别等于刚看到的低字和高字。第三次停在 `0x80494e7`，执行 `si` 跨过 `mov $0x1,%eax` 后 `$eax` 为 1，说明两次比较都相等。继续运行后程序打印 `Phase 1 defused. How about the next one?`。

## 用原程序验证

```sh
make -B build/phase0-6.txt
cat build/t02-phase1.txt
./materials/bomb build/phase0-6.txt
```

```text
1107296256 1101196553
```

完整运行仍然依次打印七个阶段的成功消息，最后输出：

```text
Congratulations! You've defused the bomb!
```

只把第二行的第一个数从 `1107296256` 改成 `1107296257`，保留其余行不变：

```sh
sed '2s/^1107296256/1107296257/' build/phase0-6.txt > /tmp/lab04-phase1-wrong.txt
./materials/bomb /tmp/lab04-phase1-wrong.txt
```

```text
Well done! You seem to have warmed up!

BOOM!!!
The bomb has blown up.
That's number 2.  Keep going!
...
Congratulations! You've defused the bomb!
```

phase0 仍然通过，phase1 在第一次字比较时就调用 `explode_bomb`，然后主程序继续读入下一行并完成后六个阶段。和上一题的观察一样，这次退出状态也是 0，所以要看阶段消息而不是只看退出码。若改为把两个数对调，第一处比较就会失败；两处比较都相等才是本关的成功路径。

## 提交时的写法

题面“实验结果提交”的注意 2 规定，多个数字以**一个空格**分隔，每个数以十进制整数书写，前面不能有正号，首尾不能有其它字符。本关按这个格式写成 `1107296256 1101196553`，中间只有一个空格，共 21 个字符。`sscanf` 的 `%d %d` 自身并不检查这些格式细节，它只检查是否成功解析出两个整数；因此能通过本关的文本不一定等于填空题要求的规范答案，提交时以题面规定为准。

[源码](solve.py) · [配套的简短位模式说明](../details/t02-phase1-float.md) · [实验目录](../README.md)
