# 2.3 循环 phase2（选做）

[实验四 2.3](../实验四.pdf) 把 phase2 标为选做，配套的[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)把它列为第三关“循环”。这一关先让程序把一行读成九个整数，再逐对检查相邻两项之间的关系。下面的反汇编、寄存器和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 九个整数从哪里来

[主程序](../materials/bomb.c)在 phase1 之后继续读入一行：

```c
input = read_line();
if( phase_2(input) ) {
    phase_defused();
    printf("That's number 2.  Keep going!\n");
}
```

phase2 的前几条指令先为九个整数留出空间，再调用一个解析函数：

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_2 materials/bomb
```

```asm
080494ee <phase_2>:
 80494ee: push   %ebp
 80494ef: mov    %esp,%ebp
 80494f1: push   %ebx
 80494f2: sub    $0x34,%esp
 80494f5: sub    $0x4,%esp
 80494f8: push   $0x9
 80494fa: lea    -0x30(%ebp),%eax
 80494fd: push   %eax
 80494fe: push   0x8(%ebp)
 8049501: call   8049ba7 <read_n_numbers>
 8049506: add    $0x10,%esp
 8049509: test   %eax,%eax
 804950b: jne    8049514 <phase_2+0x26>
 804950d: mov    $0x0,%eax
 8049512: jmp    8049574 <phase_2+0x86>
 8049514: mov    -0x30(%ebp),%eax
 8049517: cmp    $0x86,%eax
 804951c: je     804952a <phase_2+0x3c>
 804951e: call   8049ec9 <explode_bomb>
 8049523: mov    $0x0,%eax
 8049528: jmp    8049574 <phase_2+0x86>
 804952a: movl   $0x1,-0xc(%ebp)
 8049531: jmp    8049569 <phase_2+0x7b>
 8049533: mov    -0xc(%ebp),%eax
 8049536: mov    -0x30(%ebp,%eax,4),%edx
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
 8049559: call   8049ec9 <explode_bomb>
 804955e: mov    $0x0,%eax
 8049563: jmp    8049574 <phase_2+0x86>
 8049565: addl   $0x1,-0xc(%ebp)
 8049569: cmpl   $0x8,-0xc(%ebp)
 804956d: jle    8049533 <phase_2+0x45>
 804956f: mov    $0x1,%eax
 8049574: mov    -0x4(%ebp),%ebx
 8049577: leave
 8049578: ret
```

`phase_2` 依次压入三个实参：9、`-0x30(%ebp)` 的地址、输入行地址。它与下面的调用等价：

```c
read_n_numbers(input, arr, 9);
```

`read_n_numbers` 重复用 `strtok` 取下一段。分隔字符串的地址 `0x804a363` 里是 `", \t"`（逗号、空格、制表符），每取出一段就用 `0x804a367` 处的格式 `"%d"` 调用 `sscanf`，把结果写入数组的第 `i` 项；`sscanf` 返回值不大于 0 或取不到下一段就调用 `explode_bomb`。九个整数都写入后函数返回 1，`phase_2` 才继续检查。从 `-0x30(%ebp)` 起连续的九个四字节槽（最后一项在 `-0x10(%ebp)`）就是这次要填的数组 `arr[0]` 到 `arr[8]`。

## 第一项必须是 134

解析成功后，`phase_2` 先取 `arr[0]`：

```asm
8049514: mov    -0x30(%ebp),%eax
8049517: cmp    $0x86,%eax
804951c: je     804952a <phase_2+0x3c>
```

`0x86` 就是十进制的 134。不相等就调用 `explode_bomb` 并返回 0；相等才进入循环。所以正确答案的第一个数是 `134`。

## 循环检查相邻两项

循环变量在 `-0xc(%ebp)`。`0x804952a` 把它设为 1，循环条件 `0x8049569` 要求它不大于 8；每次通过检查后在 `0x8049565` 加一。因此 `i` 依次取 1 到 8，对 `arr[i]` 和 `arr[i-1]` 做一次检查。

在循环体里，`mov -0x30(%ebp,%eax,4),%edx` 以 `%eax` 为下标，按“基址 + 下标 × 4”读取一个四字节整数。`edx` 装的是 `arr[i]`。随后：

1. `%eax = i - 1`，于是 `%ecx = arr[i-1]`。
2. `%ebx = i`，`%eax = 0 - %ebx = -i`。
3. `add %eax,%eax` 后 `%eax = -2i`。
4. `add %ecx,%eax` 得 `arr[i-1] - 2i`，再 `add $0x1,%eax` 得 `arr[i-1] - 2i + 1`。
5. `cmp %eax,%edx` 比较 `arr[i]` 与上面算出的值；`je` 成立就继续，否则 `explode_bomb`。

换成递推式就是：

```text
arr[0] = 134
arr[i] = arr[i-1] - 2i + 1 = arr[i-1] - (2i - 1),   i = 1, 2, ..., 8
```

第一步从 134 减去第 1 个奇数，之后每步减去下一个更大的奇数。前 $i$ 个奇数之和是 $i^2$，所以也可以直接写成 `arr[i] = 134 - i²`。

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

循环结束后 `0x804956f` 把 `%eax` 设为 1，返回成功。[phase2 的解题脚本](solve.py)从首项 `0x86` 出发，按同样的奇数步长追加八次，再用单个空格连接：

```sh
python3 t03-phase2-loop/solve.py
```

```text
134 133 130 125 118 109 98 85 70
```

九个数放在同一行，不带列表括号或逗号；逗号、空格、制表符虽然都能被 `strtok` 当成输入分隔符，但按题面的提交格式应使用一个空格分隔。

## 用原程序验证

```sh
cd labs/lab04
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

在 phase1 成功消息之后会看到：

```text
Phase 1 defused. How about the next one?
That's number 2.  Keep going!
Halfway there!
...
Congratulations! You've defused the bomb!
```

把第三行的第一个数从 134 改成 135：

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

第一项检查不通过，程序在 `0x804951e` 调用 `explode_bomb`，然后仍然继续读入后面几行；退出状态仍是 0。是否通过要看 `That's number 2.  Keep going!` 是否出现。

## 在 GDB 中查看解析后的数组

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

这次运行的关键输出是：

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

`0x8049514` 是 `read_n_numbers` 返回后的第一条指令，`%eax = 1` 表示解析成功，`x/9dw` 按十进制显示 `-0x30(%ebp)` 开始的九个四字节单元，与上面的表一致。第二个断点停在循环判断全部通过之后，此时 `%eax` 里还留着最后一轮比较时的 70；单步执行 `mov $0x1,%eax` 后才变成 1，这个返回值正是 `main` 用来打印成功消息的值。

[源码](solve.py) · [配套的简短说明](../details/t03-phase2-loop.md) · [上题](../t02-phase1-float/README.md) · [实验目录](../README.md)
