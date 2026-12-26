# 2.3 循环 phase2（选做）：九个整数要满足什么关系？

[实验四 2.3](../实验四.pdf) 把 phase2 标为选做，配套的[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)把它列为第三关“循环”。它把一行读成九个整数，再逐对检查相邻两项。下面的反汇编、寄存器和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 这一行怎样变成九个整数

[主程序](../materials/bomb.c)在 phase1 之后继续读一行，`phase_2` 返回非零后才打印 `That's number 2.  Keep going!`。这个阶段先调用 `read_n_numbers`：

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_2 materials/bomb
```

```asm
080494ee <phase_2>:
...
 80494f8: push   $0x9
 80494fa: lea    -0x30(%ebp),%eax
 80494fd: push   %eax
 80494fe: push   0x8(%ebp)
 8049501: call   8049ba7 <read_n_numbers>
 8049506: add    $0x10,%esp
 8049509: test   %eax,%eax
 804950b: jne    8049514 <phase_2+0x26>
...
```

三个实参依次是 9、`-0x30(%ebp)` 的地址、输入行地址，相当于 `read_n_numbers(input, arr, 9)`。`read_n_numbers` 用 `strtok` 连续取段；`0x804a363` 处的分隔字符串是 `", \t"`，每段再用 `0x804a367` 处的 `"%d"` 调用 `sscanf`。失败或取不够九段就调用 `explode_bomb`；成功返回 1 后，`phase_2` 才检查数组。

九个四字节槽从 `-0x30(%ebp)` 开始，依次是 `arr[0]` 到 `arr[8]`；最后一项在 `-0x10(%ebp)`。

## 第一个数为什么必须是 134

```asm
 8049514: mov    -0x30(%ebp),%eax
 8049517: cmp    $0x86,%eax
 804951c: je     804952a <phase_2+0x3c>
 804951e: call   8049ec9 <explode_bomb>
```

`0x86` 是十进制的 134。`arr[0]` 不等于它就会调用 `explode_bomb` 并返回 0；相等才进入下一段，因此答案从 `134` 开头。

## i 从 1 走到 8 时检查什么

`-0xc(%ebp)` 是循环变量。它在 `0x804952a` 被设为 1，`0x8049569` 的 `cmpl $0x8` 后 `jle` 让循环继续；每通过一次比较，`0x8049565` 把它加一。循环体里的关键指令是：

```asm
 8049533: mov    -0xc(%ebp),%eax
 8049536: mov    -0x30(%ebp,%eax,4),%edx
...
 804953a: mov    -0xc(%ebp),%eax
 804953d: sub    $0x1,%eax
 8049540: mov    -0x30(%ebp,%eax,4),%ecx
 8049544: mov    -0xc(%ebp),%ebx
 8049547: mov    $0x0,%eax
 804954c: sub    %ebx,%eax
 804954e: add    %eax,%eax
 8049550: add    %ecx,%eax
 8049552: add    $0x1,%eax
 8049555: cmp    %eax,%edx
 8049557: je     8049565 <phase_2+0x77>
```

`mov -0x30(%ebp,%eax,4),%edx` 按“基址 + 下标 × 4”取 `arr[i]`；`-0xc` 减一后，`%ecx` 取到 `arr[i-1]`。接着 `%eax = -i`，`add %eax,%eax` 得到 `-2i`，再加 `%ecx` 和 1，最后与 `edx` 比较。写成 C 的式子就是：

```text
arr[0] = 134
arr[i] = arr[i-1] - 2i + 1 = arr[i-1] - (2i - 1)
```

`i` 从 1 到 8，每步减去下一个奇数。前 $i$ 个奇数之和是 $i^2$，所以也可以写成 `arr[i] = 134 - i²`。逐项算出：

| `i` | 减去的奇数 | `arr[i]` |
|---:|---:|---:|
| 0 | — | 134 |
| 1 | 1 | 133 |
| 2 | 3 | 130 |
| 3 | 5 | 125 |
| 4 | 7 | 118 |
| 5 | 9 | 109 |
| 6 | 11 | 98 |
| 7 | 13 | 85 |
| 8 | 15 | 70 |

八轮结束后 `0x804956f` 把 `%eax` 设为 1，返回成功。[phase2 的解题脚本](solve.py) 从 `0x86` 开始，每轮追加 `values[-1] - (2*index - 1)`，再把这些数用单个空格接起来：

```sh
python3 t03-phase2-loop/solve.py
```

```text
134 133 130 125 118 109 98 85 70
```

## 把这一行交回原程序

```sh
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

在 phase1 的消息之后，phase2 通过时会多出 `That's number 2.  Keep going!`。只改第三行第一个数来做反例：

```sh
sed '3s/^134 /135 /' build/phase0-6.txt > /tmp/lab04-phase2-wrong.txt
./materials/bomb /tmp/lab04-phase2-wrong.txt
```

```text
Phase 1 defused. How about the next one?

BOOM!!!
The bomb has blown up.
Halfway there!
...
Congratulations! You've defused the bomb!
```

`arr[0] = 135` 在 `0x804951e` 处被拒绝。和前面一样，`explode_bomb` 不会停止程序；它继续处理后面几行，退出状态仍是 0。判断看 `That's number 2.  Keep going!` 有没有出现。

## 在 GDB 中看解析后的九项

```gdb
set pagination off
break *0x8049514
break *0x804956f
run build/phase0-6.txt
p $eax
x/9dw $ebp-0x30
continue
p $eax
si
p $eax
continue
```

```text
Breakpoint 1, 0x08049514 in phase_2 ()
$1 = 1
0xffffdac8:	134	133	130	125
0xffffdad8:	118	109	98	85
0xffffdae8:	70
Breakpoint 2, 0x0804956f in phase_2 ()
$2 = 70
0x08049574 in phase_2 ()
$3 = 1
```

`0x8049514` 是 `read_n_numbers` 返回后的第一条指令；`%eax = 1` 说明九个数都读到了，`x/9dw` 显示解析后的数组。第二处断点位于循环结束之后，此时 `%eax` 还留着最后一轮比较的 70；`si` 执行 `mov $0x1,%eax` 后才变成 1，这正是 `main` 判断成功用的返回值。

phase2 用递推把九个数固定下来；下一关 [phase3](../t04-phase3-switch/README.md) 则把第一个输入当地址表的索引，从十段分支里选一段。

[源码](solve.py) · [补充说明](../details/t03-phase2-loop.md) · [上题](../t02-phase1-float/README.md) · [实验目录](../README.md)
