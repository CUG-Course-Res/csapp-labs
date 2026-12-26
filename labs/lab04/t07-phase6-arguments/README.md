# phase6（扩展）链表中的顺序由什么决定？

phase6 是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 6（链表/指针/结构体）。它读入七个 1 到 7 的整数，把每个数当成“从头节点向后走几步”的选择，用这七个节点重新连成一条链表，再要求链表里节点的值从小到大排列。**选中的是节点的编号或位置，比较的是节点里保存的值，两者不是同一个数。**下面的地址、链表、寄存器和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 读入的必须是 1 到 7 的一个排列

phase6 调用与 phase2 相同的 `read_n_numbers`，这次要读七个整数，数组放在 `-0x34(%ebp)`：

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_6 materials/bomb
```

```asm
08049871 <phase_6>:
 8049871: push   %ebp
 8049872: mov    %esp,%ebp
 8049874: sub    $0x58,%esp
 8049877: movl   $0x804c130,-0x18(%ebp)
 804987e: sub    $0x4,%esp
 8049881: push   $0x7
 8049883: lea    -0x34(%ebp),%eax
 8049886: push   %eax
 8049887: push   0x8(%ebp)
 804988a: call   8049ba7 <read_n_numbers>
 804988f: add    $0x10,%esp
 8049892: test   %eax,%eax
 8049894: jne    80498a0 <phase_6+0x2f>
 8049896: mov    $0x0,%eax
 804989b: jmp    80499d7 <phase_6+0x166>
```

读入后，程序先在 `0x80498a9` 的双重循环里检查每个数是否大于 0 且不大于 7（`test` 和 `cmp $0x7`），再检查任意两个位置上的数是否相等（`cmp %eax,%edx; jne`）。所以七个输入必须正好是 1 到 7 的一个排列。`-0x18(%ebp)` 在这一段最初保存的是链表头部 `0x804c130`，后面会用它遍历原链表。

## 七个节点的原始链表

用 GDB 从 `0x804c130` 开始按 `next` 指针走一遍，每个节点占 12 个字节：前四字节是节点值，接着四字节是原始编号，再四字节是 `next` 指针。

```gdb
set pagination off
set $p = 0x804c130
while $p
  printf "%p: value=%d id=%d next=%p\n", $p, *(int*)$p, *(int*)($p+4), *(void**)($p+8)
  set $p = *(void**)($p+8)
end
```

```text
0x804c130: value=9 id=1 next=0x804c124
0x804c124: value=3 id=2 next=0x804c118
0x804c118: value=6 id=3 next=0x804c10c
0x804c10c: value=7 id=4 next=0x804c100
0x804c100: value=0 id=5 next=0x804c0f4
0x804c0f4: value=2 id=6 next=0x804c0e8
0x804c0e8: value=5 id=7 next=(nil)
```

整理成表：

| 原始编号（从链表头算第几个节点） | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 节点地址 | `0x804c130` | `0x804c124` | `0x804c118` | `0x804c10c` | `0x804c100` | `0x804c0f4` | `0x804c0e8` |
| 节点内保存的值 | 9 | 3 | 6 | 7 | 0 | 2 | 5 |
| `next` 指向的编号 | 2 | 3 | 4 | 5 | 6 | 7 | 0 |

原链表的顺序恰好是编号 1、2、3、4、5、6、7；因此“编号”和“从头节点开始走的步数”在原链表上一一对应。要注意 `next` 指针的地址不是顺序排列的，链表的顺序由指针决定，不能按地址大小猜。

## 把输入的每个数换成节点指针

在 `0x804990f` 开始，程序对输入数组的每个元素 `arr[i]` 做一次遍历：

```asm
804990f: movl   $0x0,-0x10(%ebp)
8049916: jmp    804994e <phase_6+0xdd>
8049918: mov    -0x18(%ebp),%eax
804991b: mov    %eax,-0xc(%ebp)
804991e: movl   $0x1,-0x14(%ebp)
8049925: jmp    8049934 <phase_6+0xc3>
8049927: mov    -0xc(%ebp),%eax
804992a: mov    0x8(%eax),%eax
804992d: mov    %eax,-0xc(%ebp)
8049930: addl   $0x1,-0x14(%ebp)
8049934: mov    -0x10(%ebp),%eax
8049937: mov    -0x34(%ebp,%eax,4),%eax
804993b: cmp    %eax,-0x14(%ebp)
804993e: jl     8049927 <phase_6+0xb6>
8049940: mov    -0x10(%ebp),%eax
8049943: mov    -0xc(%ebp),%edx
8049946: mov    %edx,-0x50(%ebp,%eax,4)
804994a: addl   $0x1,-0x10(%ebp)
804994e: cmpl   $0x6,-0x10(%ebp)
8049952: jle    8049918 <phase_6+0xa7>
```

`-0xc(%ebp)` 指向当前节点，`-0x14(%ebp)` 是已经走过的步数。每一步先执行 `mov 0x8(%eax),%eax`（`next` 位于节点偏移 8），让指针沿着链表前进，再让步数加一。`cmp %eax,-0x14` 后 `jl` 表示只要“步数 < 输入数”就继续走，因此：

- 输入 1：走 0 步，选头节点（原始编号 1）。
- 输入 2：走 1 步，选编号 2 的节点。
- 输入 7：走 6 步，选编号 7 的尾节点。

选中的指针依次存入 `-0x50(%ebp)` 开始的七个槽。**`arr[i]` 是选第几个节点的编号，不是要比较的节点值。**

## 按输入顺序重连、再比较节点值

`0x8049954` 起，程序把 `-0x50` 数组里的七个指针连成一条新链：第一个指针存入 `-0x18(%ebp)` 作为新的头节点，随后 `0x8049969` 的循环逐项执行 `previous->next = current`，最后在 `0x804998c` 把最后一个节点的 `next` 置零。于是**新链表的访问顺序就是输入排列的顺序**。

最后一段循环从新头节点开始，依次比较相邻两个节点中保存的值：

```asm
80499a2: mov    -0xc(%ebp),%eax
80499a5: mov    (%eax),%edx
80499a7: mov    -0xc(%ebp),%eax
80499aa: mov    0x8(%eax),%eax
80499ad: mov    (%eax),%eax
80499af: cmp    %eax,%edx
80499b1: jle    80499bf <phase_6+0x14e>
80499b3: call   8049ec9 <explode_bomb>
...
80499bf: mov    -0xc(%ebp),%eax
80499c2: mov    0x8(%eax),%eax
80499c5: mov    %eax,-0xc(%ebp)
80499c8: addl   $0x1,-0x10(%ebp)
80499cc: cmpl   $0x5,-0x10(%ebp)
80499d0: jle    80499a2 <phase_6+0x131>
```

`-0xc(%ebp)` 是当前节点的地址：`mov (%eax),%edx` 取当前节点的**值**，`mov 0x8(%eax),%eax; mov (%eax),%eax` 取下一个节点的**值**；`cmp %eax,%edx` 后 `jle` 在“当前值 <= 下一个值”时继续，否则调用 `explode_bomb`。因此按输入顺序选出的七个节点，其内部值必须从小到大。

把原来的节点按“值”排序，得到值序列和对应的编号：

| 节点值（升序） | 0 | 2 | 3 | 5 | 6 | 7 | 9 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 对应的原始编号 | 5 | 6 | 2 | 7 | 3 | 4 | 1 |

所以输入就是按这个顺序排列的编号：

```text
5 6 2 7 3 4 1
```

## 用原程序验证

```sh
cd labs/lab04
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

第七行是本题的输入。完整运行在此后输出最后一行 `Congratulations! You've defused the bomb!`。把第七行换成 `5 6 2 7 3 1 4`，前六阶段仍然通过，第七阶段在最后的节点值比较处打印 `BOOM!!!`；换成 `5 6 2 7 3 4 4` 则在更早的“是否重复”检查处就爆炸。本次只有 `5 6 2 7 3 4 1` 完整通过。

## 在 GDB 中看排列和重连后的值

在读取并检查完七个整数之后、选节点之前、链表连好之后各设一个断点：

```gdb
set pagination off
break *0x804990f
break *0x8049954
break *0x8049993
run build/phase0-6.txt
x/7dw $ebp-0x34
continue
x/7wx $ebp-0x50
continue
set $p = *(void**)($ebp-0x18)
while $p
  printf "value=%d ", *(int*)$p
  set $p = *(void**)($p+8)
end
printf "\n"
continue
```

关键输出：

```text
Breakpoint 1, 0x0804990f in phase_6 ()
0xffffdac4:	5	6	2	7
0xffffdad4:	3	4	1
Breakpoint 2, 0x08049954 in phase_6 ()
0xffffdaa8:	0x0804c100	0x0804c0f4	0x0804c124	0x0804c0e8
0xffffdab8:	0x0804c118	0x0804c10c	0x0804c130
Breakpoint 3, 0x08049993 in phase_6 ()
value=0 value=2 value=3 value=5 value=6 value=7 value=9
```

第一处确认输入的七个整数。第二处的七个指针依次指向编号 5、6、2、7、3、4、1 的节点，例如第一个 `0x804c100` 的 `value` 是 0。第三处沿重连后的 `next` 链走，读出的节点值是 `0 2 3 5 6 7 9`，已经从小到大，后面的相邻比较会全部通过。继续运行就会打印最后一条成功消息。

[源码](solve.py) · [配套的简短说明](../details/t07-phase6-arguments.md) · [上题](../t06-phase5-chain/README.md) · [实验目录](../README.md)
