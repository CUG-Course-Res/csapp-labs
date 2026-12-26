# phase5：查表时下标和值有什么区别？

这是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 5（指针与查表）。

phase4 的 `So you got that one.  Try this one.` 之后，`main` 读入下一行，在 `80493ea: call 80497e5 <phase_5>` 调用第五关；返回非零时它会打印地址 `0x804a150` 处的 `"Good work!  On to the next..."`。这一关读两个整数：第一个数只取低四位，作为表的初始下标；之后每到一个位置，就用表里的值当作下一个位置，直到停在 15。第二个数要等于沿途经过的下标之和。这里要分清三件事：**当前位置、从这里读出的值、累计和**。

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_5 materials/bomb
```

## 两个输入先被放成下标和目标

```asm
 80497eb: lea    -0x1c(%ebp),%eax
 80497ee: push   %eax
 80497ef: lea    -0x18(%ebp),%eax
 80497f2: push   %eax
 80497f3: push   $0x804a20f
 80497f8: push   0x8(%ebp)
 80497fb: call   80490d0 <__isoc99_sscanf@plt>
 8049803: mov    %eax,-0x14(%ebp)
 8049806: cmpl   $0x1,-0x14(%ebp)
 804980a: jg     8049818 <phase_5+0x33>
 804980c: call   8049ec9 <explode_bomb>
 8049818: mov    -0x18(%ebp),%eax
 804981b: and    $0xf,%eax
 804981e: mov    %eax,-0x18(%ebp)
```

和 phase1 一样这里是两个 `%d`，但压栈顺序相反：这次第一个整数进入 `-0x18(%ebp)`，第二个进入 `-0x1c(%ebp)`。`sscanf` 的返回值放在 `-0x14`，`cmpl $0x1` 后的 `jg` 要求它大于 1，也就是读到了两个数。`and $0xf` 只保留第一个数的最低四位，于是 `-0x18(%ebp)` 变成 0 到 15 的初始下标。下面把 `-0x18` 记作 `x`，把 `-0x1c` 的第二个输入记作 `y`。

## 循环每走一步改哪三个槽

```asm
 8049821: movl   $0x0,-0xc(%ebp)
 8049828: movl   $0x0,-0x10(%ebp)
 804982f: jmp    8049848 <phase_5+0x63>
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
 804985e: call   8049ec9 <explode_bomb>
 8049863: mov    $0x0,%eax
 8049868: jmp    804986f <phase_5+0x8a>
 804986a: mov    $0x1,%eax
```

`-0xc(%ebp)` 和 `-0x10(%ebp)` 的开头都被清零；一个将从 0 开始数步数，一个将成为累计和。`0x804982f` 的 `jmp` 直接跳到 `0x8049848` 的检查，所以第一次看的是**还没查过表的初始 `x`**。检查是 `cmp $0xf; jne 8049831`：只要 `x` 还不是 15，就跳回循环体。

循环体做三件事：

- `addl $0x1,-0xc(%ebp)`：步数 `count` 加一。
- `mov -0x18(%ebp),%eax` 后用 `mov 0x804c200(,%eax,4),%eax` 按“表基址 + `x` × 4”读出 `table[x]`，再写回 `-0x18(%ebp)`。旧的当前位置被读出的值覆盖，所以读出的值到下一轮才作为下标使用。
- `mov -0x18(%ebp),%eax; add %eax,-0x10(%ebp)`：把**新**的 `x` 加进累计和 `sum`。初始值不计入，但如果新值是终点 15，它会参加求和。

当 `x` 到 15 时，循环不再回跳，接着做两次比较：`cmpl $0x6,-0xc(%ebp); jne ...` 要求 `count == 6`；然后 `mov -0x1c(%ebp),%eax; cmp %eax,-0x10(%ebp); je 804986a` 要求 `sum == y`。两关都过才把返回值设为 1。

## 表里到底有哪些值

用 GDB 读 `0x804c200` 起的 16 个四字节整数：

```gdb
x/16dw 0x804c200
```

按顺序列出就是：

| 下标 | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `table[下标]` | 10 | 2 | 14 | 7 | 8 | 12 | 15 | 11 | 0 | 4 | 1 | 13 | 3 | 9 | 6 | 5 |

从 0 开始走一遍。每轮先把当前位置记下来，再按表项改写下标，并把新下标加入 sum：

| 步骤 | 查表前 `x` | 查表后 `x = table[x]` | `count` | `sum` |
|---:|---:|---:|---:|---:|
| 初值 | 0 | — | 0 | 0 |
| 1 | 0 | 10 | 1 | 10 |
| 2 | 10 | 1 | 2 | 11 |
| 3 | 1 | 2 | 3 | 13 |
| 4 | 2 | 14 | 4 | 27 |
| 5 | 14 | 6 | 5 | 33 |
| 6 | 6 | 15 | 6 | 48 |

第 6 步之后 `x=15`，下一轮在 `0x804984e` 不再回跳，循环结束。此时 `count = 6`、`sum = 48`，正好满足两个检查。把 16 个起点都顺着同一条规则走，累计和是 48 的只有两条：从 0 出发要 6 步，从 8 出发要 7 步；加上 `count == 6` 的限制，只剩 `x=0` 的路径。因此答案是：

```text
0 48
```

因为第一步只保留低四位，符合 `x & 0xf == 0` 的数（例如 16）也会选到同一张表；脚本选择 0。

## 用原程序确认

把第六行输入 `0 48`，phase5 通过后会出现 `Good work!  On to the next...`。把第六行换成 `8 48`，累计和虽然仍是 48，却要走 7 步，`cmpl $0x6` 会失败；换成 `0 47`，步数对了而 sum 不相等。这两种输入都会看到 `BOOM!!!`，看不到 `Good work!`。

在 GDB 里可以直接看每一轮循环头处的状态。`0x8049848` 是检查 `x` 是否等于 15 的地方，设置一个每次自动打印三个槽再继续的断点：

```gdb
break *0x8049848
commands
silent
printf "x=%d count=%d sum=%d\n", *(int*)($ebp-0x18), *(int*)($ebp-0xc), *(int*)($ebp-0x10)
continue
end
run build/phase0-6.txt
```

它会依次打印 `x=0 count=0 sum=0`、`x=10 count=1 sum=10`、`x=1 count=2 sum=11`、`x=2 count=3 sum=13`、`x=14 count=4 sum=27`、`x=6 count=5 sum=33`、`x=15 count=6 sum=48`，与上表完全对应。

到这里，查表的过程已经走通。[phase5 的解题脚本](solve.py) 只是把已经推得的 `0 48` 写出来，本身不查表；下一关 [phase6](../t07-phase6-arguments/README.md) 把类似的选择搬到七节点的链表上，但最后比较的是节点里保存的值。

[源码](solve.py) · [补充说明](../details/t06-phase5-chain.md) · [上一关 phase4](../t05-phase4-arithmetic/README.md) · [下一关 phase6](../t07-phase6-arguments/README.md) · [实验目录](../README.md)
