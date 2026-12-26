# phase3（扩展）分支编号等于分支结果吗？

phase3 是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 3（条件/分支）。它读入两个整数：第一个数用来从十段分支代码中选出一段，第二个数要与那一段写入的值相等。**选择哪段代码的下标，不等于该段最后给出的值。**下面的反汇编、寄存器和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 先读入两个整数

phase3 的开头与 phase1 一样调用 `sscanf`，格式串仍是 `0x804a20f` 处的 `"%d %d"`：

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_3 materials/bomb
```

```asm
08049579 <phase_3>:
 8049579: push   %ebp
 804957a: mov    %esp,%ebp
 804957c: sub    $0x18,%esp
 804957f: movl   $0x0,-0xc(%ebp)
 8049586: movl   $0x0,-0x10(%ebp)
 804958d: lea    -0x18(%ebp),%eax
 8049590: push   %eax
 8049591: lea    -0x14(%ebp),%eax
 8049594: push   %eax
 8049595: push   $0x804a20f
 804959a: push   0x8(%ebp)
 804959d: call   80490d0 <__isoc99_sscanf@plt>
 80495a2: add    $0x10,%esp
 80495a5: mov    %eax,-0x10(%ebp)
 80495a8: cmpl   $0x1,-0x10(%ebp)
 80495ac: jg     80495bd <phase_3+0x44>
 80495ae: call   8049ec9 <explode_bomb>
 80495b3: mov    $0x0,%eax
 80495b8: jmp    8049652 <phase_3+0xd9>
```

与 phase1 一样，先压入第二个目标变量 `-0x18(%ebp)`，再压入第一个目标变量 `-0x14(%ebp)`，所以第一个整数在 `-0x14`，第二个在 `-0x18`。`cmpl $0x1` 后 `jg` 要求 `sscanf` 的成功项数大于 1，也就是两个整数都必须读到。这两个变量分别记作 `x` 和 `y`：

- `x = -0x14(%ebp)`：第一个整数，用来选择分支。
- `y = -0x18(%ebp)`：第二个整数，用来和分支设置的值比较。
- `-0xc(%ebp)`：分支要写入的“应得值”，比较时用到；它的初始值 0 会被下面的分支覆盖。

## 第一个数怎样选出分支

```asm
80495bd: mov    -0x14(%ebp),%eax
80495c0: sub    $0xfe,%eax
80495c5: cmp    $0x9,%eax
80495c8: ja     804962d <phase_3+0xb4>
80495ca: mov    0x804a218(,%eax,4),%eax
80495d1: jmp    *%eax
```

`0xfe` 是十进制 254。`sub $0xfe,%eax` 把 `x` 变成 `x - 254`；`cmp $0x9` 后用无符号 `ja` 判断，超出 0 到 9 就跳到 `explode_bomb`。这等价于要求 `x` 在 254 到 263 之间，然后以 `x - 254` 为下标读取 `0x804a218` 处的跳转表。

跳转表有十项，每一项是四字节地址。用 GDB 可以直接把它显示出来：

```gdb
x/10wx 0x804a218
```

```text
0x804a218:	0x080495d3	0x080495dc	0x080495e5	0x080495ee
0x804a228:	0x080495f7	0x08049600	0x08049609	0x08049612
0x804a238:	0x0804961b	0x08049624
```

`mov 0x804a218(,%eax,4),%eax` 按“基址 + 下标 × 4”取出地址，然后 `jmp *%eax` 把控制权交给它。这个做“按值跳去某段代码”的结构就是 `switch` 语句的跳转表。注意跳转表的下标 0 对应的是输入 `x = 254`，不是 `x = 0`。

## 十段分支各自写入什么

跟过跳转表后，每个目标地址都是一段只做 `movl $值,-0xc(%ebp)` 然后跳到汇合点 `0x8049639` 的代码。对应的十进制值只有两种：`0xbd = 189` 和 `0x3e5 = 997`。把十项逐项对应起来：

| `x` | `x - 254` | 跳转目标 | 写入 `-0xc(%ebp)` 的值 | 要求的 `y` |
|---:|---:|---:|---:|---:|
| 254 | 0 | `0x080495d3` | `0xbd` | 189 |
| 255 | 1 | `0x080495dc` | `0xbd` | 189 |
| 256 | 2 | `0x080495e5` | `0x3e5` | 997 |
| 257 | 3 | `0x080495ee` | `0xbd` | 189 |
| 258 | 4 | `0x080495f7` | `0x3e5` | 997 |
| 259 | 5 | `0x08049600` | `0xbd` | 189 |
| 260 | 6 | `0x08049609` | `0x3e5` | 997 |
| 261 | 7 | `0x08049612` | `0x3e5` | 997 |
| 262 | 8 | `0x0804961b` | `0xbd` | 189 |
| 263 | 9 | `0x08049624` | `0x3e5` | 997 |

比如 `x = 254` 时，下标为 0，取到 `0x080495d3`，那里执行 `movl $0xbd,-0xc(%ebp)`，所以第二个数必须是 189。`x = 256` 时选中的是同一类分支，但那段写的是 997。分支编号（下标）是 0、1、2……，分支最终给出的比较值却是 189 或 997，三者不是一回事。

## 汇合点比较哪个变量

所有分支最后都跳到 `0x8049639`：

```asm
8049639: mov    -0x18(%ebp),%eax
804963c: cmp    %eax,-0xc(%ebp)
804963f: je     804964d <phase_3+0xd4>
8049641: call   8049ec9 <explode_bomb>
8049646: mov    $0x0,%eax
804964b: jmp    8049652 <phase_3+0xd9>
804964d: mov    $0x1,%eax
8049652: leave
8049653: ret
```

`mov -0x18(%ebp),%eax` 把第二个输入存入 `%eax`；`cmp %eax,-0xc(%ebp)` 做的是内存中的 `-0xc` 减去 `%eax`，两者相等时 `je` 成立，把 `%eax` 设为 1 并返回。否则调用 `explode_bomb` 并返回 0。

因此本关接受的配对是上表最后一列：六组 `x` 配 189，四组 `x` 配 997，共十组。[phase3 的解题脚本](solve.py) 只打印其中一组 `254 189`，不表示其它九组不成立。

## 用原程序验证

```sh
cd labs/lab04
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

第四行是本题的输入。完整运行中，phase3 通过后 `main` 打印 `Halfway there!`；把第四行换成上面的任何一组，例如 `256 997` 或 `263 997`，也可以用同一份文件通过本题。相反，把第四行写成 `254 190`，就会在 phase3 的 `0x8049641` 调用 `explode_bomb`，看不到 `Halfway there!`。本次对全部十组都用 `materials/bomb` 直接运行过，十组都出现该消息。

## 在 GDB 中单步确认

在比较下标之前和汇合点各设一个断点：

```gdb
set pagination off
break *0x80495c5
break *0x8049639
run build/phase0-6.txt
p/d $eax
si
si
si
si
x/i $eip
continue
x/wd $ebp-0xc
x/wd $ebp-0x18
continue
```

对输入 `254 189`，关键输出是：

```text
Breakpoint 1, 0x080495c5 in phase_3 ()
$1 = 0
0x080495c8 in phase_3 ()
0x080495ca in phase_3 ()
0x080495d1 in phase_3 ()
0x080495d3 in phase_3 ()
=> 0x80495d3 <phase_3+90>:	movl   $0xbd,-0xc(%ebp)
Breakpoint 2, 0x08049639 in phase_3 ()
0xffffdaec:	189
0xffffdae0:	189
```

第一处停在 `x - 254` 算完、`cmp` 之前，`%eax = 0` 就是 `254 - 254` 的下标。连续单步经过比较、读取表项和间接跳转后，`%eip` 到达表项 `0x080495d3`，下一条指令把 189 写入 `-0xc(%ebp)`。汇合点处 `-0xc` 和 `-0x18` 都是 189，随后的 `cmp` 使 `je` 成立；继续运行会打印 `Halfway there!`。

[源码](solve.py) · [配套的简短说明](../details/t04-phase3-switch.md) · [上题](../t03-phase2-loop/README.md) · [实验目录](../README.md)
