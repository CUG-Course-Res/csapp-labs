# phase3（扩展）：分支编号等于分支结果吗？

phase3 是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 3（条件/分支）。它先读两个整数，用第一个数从十段代码里选一段，再要求第二个数等于那一段写入的常量。下面的地址、表项和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 两个整数分别放在哪里

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_3 materials/bomb
```

```asm
08049579 <phase_3>:
...
 804958d: lea    -0x18(%ebp),%eax
 8049590: push   %eax
 8049591: lea    -0x14(%ebp),%eax
 8049594: push   %eax
 8049595: push   $0x804a20f
 804959a: push   0x8(%ebp)
 804959d: call   80490d0 <__isoc99_sscanf@plt>
 80495a5: mov    %eax,-0x10(%ebp)
 80495a8: cmpl   $0x1,-0x10(%ebp)
 80495ac: jg     80495bd <phase_3+0x44>
 80495ae: call   8049ec9 <explode_bomb>
```

`sscanf` 从 `0x804a20f` 处的 `"%d %d"` 取两个整数。第一个落在 `-0x14(%ebp)`，第二个落在 `-0x18(%ebp)`；把前者记作 `x`，后者记作 `y`。`cmpl $0x1` 后的 `jg` 要求成功填入的项数大于 1，也就是两个数都存在。

## 第一个数怎样选到一段分支

```asm
 80495bd: mov    -0x14(%ebp),%eax
 80495c0: sub    $0xfe,%eax
 80495c5: cmp    $0x9,%eax
 80495c8: ja     804962d <phase_3+0xb4>
 80495ca: mov    0x804a218(,%eax,4),%eax
 80495d1: jmp    *%eax
```

`0xfe` 是十进制 254。`sub $0xfe` 后 `%eax = x - 254`，无符号比较 `ja` 要求它不超过 9，因此 `x` 只能取 254 到 263。随后 `mov 0x804a218(,%eax,4),%eax` 从跳转表取出地址，`jmp *%eax` 跳过去。用 GDB 可直接看这十个地址：

```gdb
x/10wx 0x804a218
```

```text
0x804a218:	0x080495d3	0x080495dc	0x080495e5	0x080495ee
0x804a228:	0x080495f7	0x08049600	0x08049609	0x08049612
0x804a238:	0x0804961b	0x08049624
```

表的下标 0 对应输入 `x = 254`，不是 `x = 0`。每个目标地址处只有一条 `movl $值,-0xc(%ebp)`，然后跳到汇合点 `0x8049639`。把十项逐一对应起来：

| `x` | 下标 `x-254` | 跳转目标 | 写入 `-0xc` 的值 | 应有 `y` |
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

## 汇合点比较的是哪个变量

```asm
 8049639: mov    -0x18(%ebp),%eax
 804963c: cmp    %eax,-0xc(%ebp)
 804963f: je     804964d <phase_3+0xd4>
 8049641: call   8049ec9 <explode_bomb>
...
 804964d: mov    $0x1,%eax
```

`mov -0x18(%ebp),%eax` 读的是第二个输入 `y`，`cmp %eax,-0xc(%ebp)` 比较分支写入的值与 `y`。相等就跳到 `0x804964d`，把 `%eax` 设为 1 后返回；不等则爆炸并返回 0。因此上表最后一列就是全部十组有效配对：六组配 189，四组配 997。[phase3 的解题脚本](solve.py) 只取其中一组：

```sh
python3 t04-phase3-switch/solve.py
```

```text
254 189
```

## 用原程序看两组输入

```sh
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

第四行是 phase3 的输入；通过后 `main` 会打印 `Halfway there!`。把第四行换成 `256 997` 或 `263 997` 也仍然通过，因为它们在表中分别对应 `0x3e5` 和 `0x3e5`。本次对十组配对都用原程序直接运行过，十组都出现 `Halfway there!`。把第四行改成 `254 190`，就在 `0x8049641` 调用 `explode_bomb` 并打印 `BOOM!!!`，后面的阶段继续。

## 在 GDB 中确认下标和跳转目标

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

第一处停在 `x - 254` 算完、`cmp` 之前，`%eax = 0` 就是 `254 - 254` 的下标。四次 `si` 依次走过比较、取表项和间接跳转，`%eip` 到达 `0x080495d3`；那里把 189 写到 `-0xc(%ebp)`。到了汇合点，`-0xc` 和 `-0x18` 都是 189，后面的 `cmp` 于是让 `je` 成立。

十组有效配对说明：下标只负责选代码，比较值是分支里的常量。下一关 [phase4](../t05-phase4-arithmetic/README.md) 会把两个输入当区间边界，交给递归函数求最大值。

[源码](solve.py) · [补充说明](../details/t04-phase3-switch.md) · [上题](../t03-phase2-loop/README.md) · [实验目录](../README.md)
