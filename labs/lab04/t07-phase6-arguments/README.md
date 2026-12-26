# phase6（扩展）：链表中的顺序由什么决定？

phase6 是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 6（链表/指针/结构体）。它读入七个 1 到 7 的整数，把每个数当作“从头节点向后走几步”的选择，用选出的七个节点重新连成一条链表，再要求节点的值从小到大。选择的编号和比较的值是两回事。下面的地址、链表和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 为什么七个输入必须是 1 到 7 的排列

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_6 materials/bomb
```

```asm
08049871 <phase_6>:
...
 8049877: movl   $0x804c130,-0x18(%ebp)
...
 8049881: push   $0x7
 8049883: lea    -0x34(%ebp),%eax
 8049886: push   %eax
 8049887: push   0x8(%ebp)
 804988a: call   8049ba7 <read_n_numbers>
...
```

它把这个阶段和 phase2 共用的 `read_n_numbers` 调用了第三次参数为 7 的形式，七个数存进 `-0x34(%ebp)` 开始的七个四字节槽。之后的双重循环先检查每个数大于 0 且不大于 7，再检查任意两个数不相等，否则调用 `explode_bomb`。所以有效输入正好是 1 到 7 的一个排列。`-0x18(%ebp)` 保存着原链表的头地址 `0x804c130`，后面会从这里遍历。

## 原链表里的七个节点各是什么

用 GDB 按 `next` 指针走完一遍。每节点占 12 字节：前四字节是节点值，接着四字节是原始编号，再四字节是 `next` 指针。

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

| 原始编号（从链表头算第几个） | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 节点地址 | `0x804c130` | `0x804c124` | `0x804c118` | `0x804c10c` | `0x804c100` | `0x804c0f4` | `0x804c0e8` |
| 节点值 | 9 | 3 | 6 | 7 | 0 | 2 | 5 |
| `next` 指向的编号 | 2 | 3 | 4 | 5 | 6 | 7 | 0 |

原链表从头到尾正好是编号 1 到 7，所以“编号”与“从头开始走的步数”在这里对应。注意地址并不是按顺序排列的，顺序由 `next` 决定。

## 输入的每个数怎样变成节点指针

```asm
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
...
 8049946: mov    %edx,-0x50(%ebp,%eax,4)
```

`-0xc(%ebp)` 指向当前节点，`-0x14(%ebp)` 是已走步数。每步先取 `0x8(%eax)` 的 `next`，再让步数加一；`cmp %eax,-0x14` 后 `jl` 表示“步数 < 输入数”就继续。因此输入 1 不走，取头节点（原始编号 1）；输入 2 走一步，取编号 2；输入 7 走六步，取编号 7。选出的七个指针依次存入 `-0x50(%ebp)`。**输入的数字是选第几个节点，不是拿这个数字与节点值比较。**

## 按输入重连，再比较节点值

`0x8049954` 起把七个指针连成新链：第一个成为新头节点，`0x8049969` 的循环逐项设置 `previous->next = current`，`0x804998c` 把最后一项的 `next` 清为零。新链的访问顺序就是输入排列的顺序。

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
...
```

`mov (%eax),%edx` 取当前节点的**值**；`mov 0x8(%eax),%eax; mov (%eax),%eax` 取下一个节点的**值**。`cmp %eax,%edx` 后 `jle` 在“当前值 <= 下一个值”时继续，否则爆炸。把原节点按值升序排好：

| 节点值（升序） | 0 | 2 | 3 | 5 | 6 | 7 | 9 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 对应的原始编号 | 5 | 6 | 2 | 7 | 3 | 4 | 1 |

按这个顺序选节点，输入就是：

```text
5 6 2 7 3 4 1
```

## 用原程序确认

```sh
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

第七行是 phase6 的输入；完成后最后打印 `Congratulations! You've defused the bomb!`。把第七行换成 `5 6 2 7 3 1 4`，前六阶段仍通过，phase6 在最后的节点值比较处打印 `BOOM!!!`；换成有重复的 `5 6 2 7 3 4 4`，在更早的重复检查处就爆炸。本次只有 `5 6 2 7 3 4 1` 完整通过。

## 在 GDB 中看排列、指针和重连结果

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

第一处是输入的七个整数。第二处的七个指针依次指向编号 5、6、2、7、3、4、1 的节点；第一个 `0x804c100` 的节点值是 0。第三处沿重连后的 `next` 链读出的值是 `0 2 3 5 6 7 9`，已经从小到大，后面的相邻比较都会通过。

到这里七行输入都能通过，phase6 的答案来自按节点值排序：`5 6 2 7 3 4 1`。回看整组题，phase0 比一行文字，phase1 比 double 的两个字，phase2 到 phase6 分别用循环、跳转表、递归、查表和链表把输入连了起来。

[源码](solve.py) · [补充说明](../details/t07-phase6-arguments.md) · [上题](../t06-phase5-chain/README.md) · [实验目录](../README.md)
