# phase5（扩展）：查表时下标和值有什么区别？

phase5 是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 5（指针与查表）。它先取第一个输入的低四位作表的下标，再反复用当前下标去读 `table[index]`，直到读到 15；第二个输入要等于沿途新下标的总和。当前位置、读出的值和累计和是三个不同的量。下面的地址、表项和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 两个输入怎样变成下标和目标的

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_5 materials/bomb
```

```asm
080497e5 <phase_5>:
...
 80497eb: lea    -0x1c(%ebp),%eax
 80497ee: push   %eax
 80497ef: lea    -0x18(%ebp),%eax
 80497f2: push   %eax
 80497f3: push   $0x804a20f
 80497f8: push   0x8(%ebp)
 80497fb: call   80490d0 <__isoc99_sscanf@plt>
...
 8049818: mov    -0x18(%ebp),%eax
 804981b: and    $0xf,%eax
 804981e: mov    %eax,-0x18(%ebp)
```

这次压栈顺序与 phase1 相反：第一个整数进入 `-0x18(%ebp)`，第二个进入 `-0x1c(%ebp)`。`cmpl $0x1` 之后 `jg` 要求 `sscanf` 至少填入两项。第一个数随后与 `0xf` 相与，只剩最低四位，得到 0 到 15 的初始下标。后面把它记作 `x`，第二个输入记作 `y`。

## 循环怎样改写下标和和

```asm
 8049821: movl   $0x0,-0xc(%ebp)
 8049828: movl   $0x0,-0x10(%ebp)
...
 8049831: addl   $0x1,-0xc(%ebp)
 8049835: mov    -0x18(%ebp),%eax
 8049838: mov    0x804c200(,%eax,4),%eax
 804983f: mov    %eax,-0x18(%ebp)
 8049842: mov    -0x18(%ebp),%eax
 8049845: add    %eax,-0x10(%ebp)
 8049848: mov    -0x18(%ebp),%eax
 804984b: cmp    $0xf,%eax
 804984e: jne    8049831 <phase_5+0x4c>
 8049850: cmpl   $0x6,-0xc(%ebp)
 8049854: jne    804985e <phase_5+0x79>
 8049856: mov    -0x1c(%ebp),%eax
 8049859: cmp    %eax,-0x10(%ebp)
 804985c: je     804986a <phase_5+0x85>
...
 804986a: mov    $0x1,%eax
```

三个槽分别承担一件事：

| 地址 | 名称 | 初值 | 作用 |
|---|---|---:|---|
| `-0x18(%ebp)` | `x` | 第一个输入的低四位 | 当前下标，每次被查表结果替换 |
| `-0xc(%ebp)` | `count` | 0 | 已完成的查表步数 |
| `-0x10(%ebp)` | `sum` | 0 | 沿路读到的新下标之和 |

循环的条件是 `x != 15`。只要当前不是 15：`count` 加一，`x = table[x]`，再把新的 `x` 加进 `sum`。所以读出的值要到下一轮才作为下标用；`sum` 计入的是读出的新值，初值不计入，终点 15 计入了。若一开始就是 15，循环一次也不执行，`count` 仍是 0。退出循环后还要同时满足 `count == 6` 和 `sum == y`，才会在 `0x804986a` 返回 1。

## 表里是哪些数

```gdb
x/16dw 0x804c200
```

```text
0x804c200 <array.2751>:	10	2	14	7
0x804c210 <array.2751+16>:	8	12	15	11
0x804c220 <array.2751+32>:	0	4	1	13
0x804c230 <array.2751+48>:	3	9	6	5
```

按下标排成一行：

| 下标 | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `table[下标]` | 10 | 2 | 14 | 7 | 8 | 12 | 15 | 11 | 0 | 4 | 1 | 13 | 3 | 9 | 6 | 5 |

把 16 个可能的初始下标都按同样的规则走一遍，累计和等于 48 的只有两条路：从 0 出发走 6 步，从 8 出发走 7 步。题目还要 `count == 6`，所以只剩 `x = 0`。`y` 就是那条路径的累加和：

| 步骤 | 查表前 `x` | 查表后 `x = table[x]` | `count` | `sum` |
|---:|---:|---:|---:|---:|
| 初值 | 0 | — | 0 | 0 |
| 1 | 0 | 10 | 1 | 10 |
| 2 | 10 | 1 | 2 | 11 |
| 3 | 1 | 2 | 3 | 13 |
| 4 | 2 | 14 | 4 | 27 |
| 5 | 14 | 6 | 5 | 33 |
| 6 | 6 | 15 | 6 | 48 |

第 6 步读到 15 后，下一轮 `cmp $0xf` 成立，循环停下。此时 `count = 6`、`sum = 48`，两关都过。[phase5 的解题脚本](solve.py) 打印的就是这两项：

```sh
python3 t06-phase5-chain/solve.py
```

```text
0 48
```

因为第一步只保留低四位，输入写成 16 的倍数也会按 0 处理；脚本用了 0。`y` 要等于 48，不是步数 6，也不是终点 15。

## 用原程序确认

```sh
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

第六行是 phase5 的输入；通过后会出现 `Good work!  On to the next...`。把第六行换成 `8 48`，路径和虽然还是 48，但要走 7 步，`cmpl $0x6` 会失败；换成 `0 47` 则累计值不相等。本次试的这两种都打印 `BOOM!!!`，没有 `Good work!`；只有 `0 48` 继续通过。

## 在 GDB 中看每一轮

```gdb
set pagination off
break *0x8049848
commands
silent
printf "x=%d count=%d sum=%d\n", *(int*)($ebp-0x18), *(int*)($ebp-0xc), *(int*)($ebp-0x10)
continue
end
run build/phase0-6.txt
```

断点设在循环开头的 `cmp $0xf` 之前；每次停下就打印三个局部变量并自动继续：

```text
x=0 count=0 sum=0
x=10 count=1 sum=10
x=1 count=2 sum=11
x=2 count=3 sum=13
x=14 count=4 sum=27
x=6 count=5 sum=33
x=15 count=6 sum=48
```

这七行就是初值和六次更新。最后一行 `x = 15` 使循环条件不成立，随后 `count == 6`、`sum == 48` 两项通过，程序返回 1。

到这儿，查表循环把下标和值分开了。下一关 [phase6](../t07-phase6-arguments/README.md) 把这个想法搬到七节点链表上，不过最后比较的换成了节点里保存的值。

[源码](solve.py) · [补充说明](../details/t06-phase5-chain.md) · [上题](../t05-phase4-arithmetic/README.md) · [实验目录](../README.md)
