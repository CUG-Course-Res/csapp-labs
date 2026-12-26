# phase6：链表中的顺序由什么决定？

这是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 6（链表/指针/结构体）。

phase5 的 `Good work!  On to the next...` 之后，`main` 读入最后一行，在 `8049419: call 8049871 <phase_6>` 调用第六关。返回非零后，它不再打印一句单独的成功消息，而是调用 `phase_defused`；七次输入都成功时，最后那句 `Congratulations! You've defused the bomb!` 就是它输出的。这一关读入七个 1 到 7 的整数，把每个数当成“从链表头往后选第几个节点”，用选出的节点重新排一条链，再要求链上节点的值从小到大。**输入的数字选的是节点，最后比较的是节点里保存的值。**

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_6 materials/bomb
```

## 七个输入为什么要正好是 1 到 7

这一关和 phase2 共用 `read_n_numbers`，只是这次数量是 7：

```asm
 8049881: push   $0x7
 8049883: lea    -0x34(%ebp),%eax
 8049886: push   %eax
 8049887: push   0x8(%ebp)
 804988a: call   8049ba7 <read_n_numbers>
 804988f: add    $0x10,%esp
 8049892: test   %eax,%eax
 8049894: jne    80498a0 <phase_6+0x2f>
```

返回值在 `%eax` 中；不为 0（`jne`）才继续。七个数存入从 `-0x34(%ebp)` 开始的七个四字节单元。随后程序先逐个检查每个数：

```asm
 80498a9: mov    -0x10(%ebp),%eax
 80498ac: mov    -0x34(%ebp,%eax,4),%eax
 80498b0: test   %eax,%eax
 80498b2: jle    80498c0 <phase_6+0x4f>
 80498b4: mov    -0x10(%ebp),%eax
 80498b7: mov    -0x34(%ebp,%eax,4),%eax
 80498bb: cmp    $0x7,%eax
 80498be: jle    80498cf <phase_6+0x5e>
 80498c0: call   8049ec9 <explode_bomb>
```

`-0x10(%ebp)` 是循环变量 i；`-0x34(%ebp,%eax,4)` 就是 `arr[i]`。`test %eax,%eax` 后 `jle` 在值小于等于 0 时爆炸；`cmp $0x7` 后 `jle` 要求值不大于 7，否则同样爆炸。接着还有一层嵌套循环，把 `arr[i]` 和它后面的每个 `arr[j]` 比较，相等就爆炸；这样七个位置上的数互不相同。1 到 7 的七个互不相同的整数正好构成一个排列。

## 七个节点原来怎样串在一起

`0x8049877` 已经把 `0x804c130` 存到 `-0x18(%ebp)`，这是原链表的头。用 GDB 顺着 `next` 指针走一遍，就能知道每个节点的内容。每个节点占 12 字节：前四个字节是节点值，接着四个字节是原始编号，再四个是 `next` 指针。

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

| 原始编号（从头数第几个） | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 节点地址 | `0x804c130` | `0x804c124` | `0x804c118` | `0x804c10c` | `0x804c100` | `0x804c0f4` | `0x804c0e8` |
| 节点值 | 9 | 3 | 6 | 7 | 0 | 2 | 5 |
| `next` 的编号 | 2 | 3 | 4 | 5 | 6 | 7 | 0 |

原链表的访问顺序刚好是编号 1 到 7，所以这个“原始编号”也就是从链表头走几步能到。但地址本身不是按顺序排的，顺序完全由 `next` 决定。

## 每个输入怎样变成一个节点指针

接下来的循环从 `-0x18` 的头指针出发，为每个 `arr[i]` 找到节点：

```asm
 8049918: mov    -0x18(%ebp),%eax
 804991b: mov    %eax,-0xc(%ebp)
 804991e: movl   $0x1,-0x14(%ebp)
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
```

`-0xc(%ebp)` 是当前节点指针，初始化为头指针；`-0x14(%ebp)` 是从 1 开始的步数。每次回到 `0x8049927`，`mov 0x8(%eax),%eax` 取当前节点的 `next` 充当新指针，`%eax`（此时装的是 `arr[i]`）和步数比较：`cmp %eax,-0x14(%ebp)` 后 `jl` 在 `步数 < arr[i]` 时继续走。因此 `arr[i]=1` 不进入循环，选头节点（编号 1）；`arr[i]=2` 走一步，选编号 2；`arr[i]=7` 走六步，选编号 7。选中的指针存进 `-0x50(%ebp)` 起的七个槽。输入的数字是“选第几个”，不是直接拿它和节点值比较。

## 重连之后，程序比较的是节点值

从 `0x8049954` 起，程序把 `-0x50` 里的指针按输入顺序连成新链：第一个指针成为新头，之后 `0x8049969` 的循环逐项执行 `previous->next = current`，最后 `0x804998c` 把末尾的 `next` 设成 0。新链的访问顺序就是输入排列的顺序。

最后从新头开始逐个比较相邻节点：

```asm
 80499a2: mov    -0xc(%ebp),%eax
 80499a5: mov    (%eax),%edx
 80499a7: mov    -0xc(%ebp),%eax
 80499aa: mov    0x8(%eax),%eax
 80499ad: mov    (%eax),%eax
 80499af: cmp    %eax,%edx
 80499b1: jle    80499bf <phase_6+0x14e>
 80499b3: call   8049ec9 <explode_bomb>
 80499bf: mov    -0xc(%ebp),%eax
 80499c2: mov    0x8(%eax),%eax
 80499c5: mov    %eax,-0xc(%ebp)
 80499c8: addl   $0x1,-0x10(%ebp)
 80499cc: cmpl   $0x5,-0x10(%ebp)
 80499d0: jle    80499a2 <phase_6+0x131>
```

`mov (%eax),%edx` 读当前节点的**值**；随后 `mov 0x8(%eax),%eax` 取 `next` 指针，再用 `mov (%eax),%eax` 读下一个节点的**值**。`cmp %eax,%edx` 比较“当前值”和“下一个值”，`jle` 在“当前值 <= 下一个值”时继续，否则调用 `explode_bomb`。循环变量 `-0x10` 从 0 到 5 共比较六对相邻节点；走完就返回 1。于是新链上的节点值必须从小到大。

把原来七个节点按节点值升序排列：

| 节点值 | 0 | 2 | 3 | 5 | 6 | 7 | 9 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 对应的原始编号 | 5 | 6 | 2 | 7 | 3 | 4 | 1 |

所以输入是：

```text
5 6 2 7 3 4 1
```

## 用原程序确认

第七行输入 `5 6 2 7 3 4 1`，最后会打印 `Congratulations! You've defused the bomb!`。把第七行换成 `5 6 2 7 3 1 4`，前六关仍通过，phase6 会在最后比较节点值时打印 `BOOM!!!`；换成有重复的 `5 6 2 7 3 4 4`，则在更早的重复检查处就爆炸。程序即使爆炸也会继续读输入，所以判断仍然看具体的阶段消息。

在 GDB 里可以分三处停：`0x804990f` 是检查完七个数的排列之后，此时 `x/7dw $ebp-0x34` 应显示 `5 6 2 7 3 4 1`；`0x8049954` 是选完七个指针之后，`x/7wx $ebp-0x50` 会给出七个节点地址；`0x8049993` 是新链连好之后，沿着 `next` 走能读到节点值 `0 2 3 5 6 7 9`，显然已经从小到大，后面的 `jle` 会全部成立。

到这里，七关的最后一步也走完了。[phase6 的解题脚本](solve.py) 只是把按节点值排序得到的编号排列写出来；把七行答案一起放进 `build/phase0-6.txt`，交给 `./materials/bomb`，就是整套验证。

[源码](solve.py) · [补充说明](../details/t07-phase6-arguments.md) · [上一关 phase5](../t06-phase5-chain/README.md) · [实验目录](../README.md)
