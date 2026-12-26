# phase2：九个整数在循环里要满足什么关系？

phase1 通过后，[主程序](../materials/bomb.c)的 `main` 又读一行，在 `804935d: call 80494ee <phase_2>` 把地址交给这一关。这是[实验四 2.3](../实验四.pdf)的选做关，[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)把它叫作“循环”。返回非零时，它会把地址 `0x804a0fd` 处的字符串交给 `puts`，也就是 `"That's number 2.  Keep going!"`。这一关要输入的不再是一条待比较的文字，而是九个十进制整数。先看这九个整数从哪里来。

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_2 materials/bomb
```

## 一行怎样拆成九个整数

`phase_2` 先把九个整数要用的空间和参数准备好：

```asm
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
```

三个 `push` 从右到左对应 `read_n_numbers(input, arr, 9)` 的三个参数：先是数量 9，再是 `-0x30(%ebp)` 这个数组地址，最后是输入行地址。它返回 1 才执行 `jne` 后的检查；返回 0 就直接让 phase2 返回 0。

看看 `read_n_numbers` 怎样取得这些数：它用 `strtok` 把输入行一段段分开，分隔符在 `0x804a363`，内容是逗号、空格和制表符（`", \t"`）；每一段再用地址 `0x804a367` 的 `"%d"` 送进 `sscanf`。每成功解析一个数，就写到 `arr[i]` 的位置，也就是 `-0x30(%ebp)` 加下标乘 4 的地址。取不出下一段或 `sscanf` 没读到数，就调 `explode_bomb`；九个数全部读完后函数返回 1。于是 `arr[0]` 到 `arr[8]` 分别在 `-0x30(%ebp)`、`-0x2c(%ebp)`……一直到 `-0x10(%ebp)`。

## 第一项先把答案的开头定下来

读整数成功后，程序马上检查数组的第一项：

```asm
 8049514: mov    -0x30(%ebp),%eax
 8049517: cmp    $0x86,%eax
 804951c: je     804952a <phase_2+0x3c>
 804951e: call   8049ec9 <explode_bomb>
 8049523: mov    $0x0,%eax
 8049528: jmp    8049574 <phase_2+0x86>
```

`-0x30(%ebp)` 是 `arr[0]`，`0x86` 是十进制的 134。`cmp $0x86,%eax` 后 `je` 才跳到 `0x804952a` 继续；不等就爆炸并返回 0。因此第一个整数只能是 134。

## 循环从 i=1 检查到 i=8

`-0xc(%ebp)` 保存循环变量。`0x804952a` 先把它设成 1，再跳到 `0x8049569` 比较：

```asm
 804952a: movl   $0x1,-0xc(%ebp)
 8049565: addl   $0x1,-0xc(%ebp)
 8049569: cmpl   $0x8,-0xc(%ebp)
 804956d: jle    8049533 <phase_2+0x45>
```

`cmpl $0x8,-0xc(%ebp)` 检查 `i` 和 8；`jle` 在 `i <= 8` 时回到循环体。通过一次检查后 `i` 加一，所以 `i` 会依次取 1、2 …… 8。循环体开头用 `%eax` 作为下标取两个相邻的数组元素：

```asm
 8049533: mov    -0xc(%ebp),%eax
 8049536: mov    -0x30(%ebp,%eax,4),%edx
 804953a: mov    -0xc(%ebp),%eax
 804953d: sub    $0x1,%eax
 8049540: mov    -0x30(%ebp,%eax,4),%ecx
```

`-0x30(%ebp,%eax,4)` 的地址是“`%ebp-0x30` 再加 `%eax*4`”，所以前一段把 `arr[i]` 放进 `%edx`；后一段把 `i-1` 放进 `%eax`，再把 `arr[i-1]` 放进 `%ecx`。下一步算的是该拿什么数和 `arr[i]` 比较：

```asm
 8049544: mov    -0xc(%ebp),%ebx
 8049547: mov    $0x0,%eax
 804954c: sub    %ebx,%eax
 804954e: add    %eax,%eax
 8049550: add    %ecx,%eax
 8049552: add    $0x1,%eax
 8049555: cmp    %eax,%edx
 8049557: je     8049565 <phase_2+0x77>
 8049559: call   8049ec9 <explode_bomb>
```

`%ebx` 装的是 i，`mov $0x0,%eax` 之后 `sub %ebx,%eax` 得到 `-i`，再 `add %eax,%eax` 就变成 `-2i`。加上 `%ecx` 里的 `arr[i-1]` 再加 1，`%eax` 就是 `arr[i-1] - 2i + 1`。`cmp %eax,%edx` 比较的是 `arr[i]`（`%edx`）与这个值；相等才 `je` 到 0x8049565 让 `i` 加一，否则调用 `explode_bomb`。

所以九个数的关系是：

```text
arr[0] = 134
arr[i] = arr[i-1] - 2i + 1，  i = 1, 2, ..., 8
```

从 i=1 开始，每步减去的依次是 1、3、5……也就是第 i 个奇数。前 i 个奇数之和为 $i^2$，所以也可以写 `arr[i] = 134 - i²`：

| `i` | 减去的奇数 | 算出的 `arr[i]` |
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

于是九个整数就是：

```text
134 133 130 125 118 109 98 85 70
```

循环结束时，`0x804956f` 把 `%eax` 置为 1，再跳到函数结尾返回；这就是 `main` 检查的“成功”返回值。

## 用原程序确认，看看它的边界在不在

把上一关和这一关的答案接起来，走到 phase2 时输入这一行，应看到 `That's number 2.  Keep going!`。把第三行的开头从 `134` 改成 `135`，phase1 的成功消息仍会出现，phase2 却会在 `0x804951e` 调用 `explode_bomb`，显示 `BOOM!!!`。程序不会因一次失败停止，它还会继续读后面的行；因此看这一关有没有通过，要看这一关的成功消息是否出现。

在 GDB 里，`0x8049514` 是 `read_n_numbers` 返回后的第一条指令。停在这里：

```gdb
break *0x8049514
run build/phase0-6.txt
p $eax
x/9dw $ebp-0x30
```

`$eax = 1` 表示解析成功；`x/9dw` 把九个四字节整数按十进制显示，正好会得到上面的九个数。再在循环结束处的 `0x804956f` 停下，单步越过 `mov $0x1,%eax` 后，`%eax` 就是 `main` 用来决定是否打印成功消息的 1。

到这里，递推关系和九个数都已经确定。[phase2 的解题脚本](solve.py) 只是从 `0x86` 开始按同一个递推写出这九项；下一步再到 `build/phase0-6.txt` 里把它们接起来验证。现在还没完：下一关不再比较固定关系，而是拿第一个数去选择一段分支，见 [phase3](../t04-phase3-switch/README.md)。

[源码](solve.py) · [补充说明](../details/t03-phase2-loop.md) · [上一关 phase1](../t02-phase1-float/README.md) · [下一关 phase3](../t04-phase3-switch/README.md) · [实验目录](../README.md)
