# 实验四 二进制程序逆向工程

本实验通过分析给定的 32 位 Linux `bomb` 程序，理解机器级代码和数据的含义。
每个 phase 都有自己的 `tNN-` 目录和输入生成脚本。

## 环境

从仓库根目录进入实验目录，后续命令均在此执行。整组构建可跳过，单题目标会自行建立输出目录。见 [Makefile](Makefile)。使用 Python 3 生成文本，课程程序无需重编译。

```sh
cd labs/lab04
```

`materials/bomb` 是 32 位 Linux 程序。
最终验证使用 SSH 服务器：

```sh
make clean
make
```

实验 PDF 明确要求 `phase0` 和 `phase1`，`phase2` 标为选做。
本仓库继续整理了 `phase0` 到 `phase6`，并在每一题中标明独立入口。

### 怎样看下面七题

[主程序](materials/bomb.c) 每次读一行并交给一个阶段。单题命令只生成并显示一行文本；最后的整体验证才让原程序读入全部七行。脚本中 phase1 和 phase2 做计算，其余阶段记录已有分析结果。演示时先看判断条件，再展示脚本输出。

反汇编将机器码显示为指令。下面统一用 Intel 语法，`cmp` 比较两个操作数并设置标志，`je` 在相等时跳转。GDB 的 `x/s` 查看字符串，`x/16dw` 按十进制查看 16 个四字节整数。地址只适用于当前附件。

## t01-phase0-string · 字符串比较

源码：[t01-phase0-string/solve.py](t01-phase0-string/solve.py)

### 题目

分析字符串比较，找出 `phase0` 要求的完整文本。

### 思路

在反汇编中找到 `strings_not_equal` 调用，再查看传给比较函数的只读字符串。
这一题的重点是确定比较对象。

### 独立构建与运行

```sh
objdump -d -Mintel --disassemble=phase_0 materials/bomb
make build/t01-phase0.txt
cat build/t01-phase0.txt
```

应得到：

```text
A text line is a sequence of ASCII characters.
```

### 现场演示

在 `phase_0` 中找到 `strings_not_equal`。它返回 0 表示相等，后面的 `test` 和 `je` 因而跳过失败分支。比较前出现的 `0x804a1e0` 是常量地址，不是要输入的数字。用下面的命令读出字符串，对照输出中的大小写、空格和最后的句点。

```sh
gdb -batch -ex 'x/s 0x804a1e0' materials/bomb
```

### 完成标准

能够指出输入字符串在只读数据中的位置，并说明第一行为什么与比较结果一致。

## t02-phase1-float · 把 double 拆成两个整数

源码：[t02-phase1-float/solve.py](t02-phase1-float/solve.py)

### 题目

分析整数转换为双精度数的过程，找出两个 32 位整数输入。

### 思路

程序先把立即数转换成双精度数，再把双精度数的低 32 位和高 32 位分别与输入比较。
脚本按同样的位级拆分过程生成答案。

### 独立构建与运行

```sh
objdump -d -Mintel --disassemble=phase_1 materials/bomb
make build/t02-phase1.txt
cat build/t02-phase1.txt
```

应得到：

```text
1107296256 1101196553
```

### 现场演示

指向脚本中的 `0x097684A1`。先转 double 得到该整数的浮点编码，再用 `<d` 按小端写成 8 字节，`<II` 每 4 字节读一个无符号数。低地址处是低 32 位，所以第一项是 1107296256。直接把原整数拆成两半会遗漏浮点数的阶码和尾数。

### 完成标准

能够解释双精度数的 64 位表示如何拆成低位和高位两个十进制整数。

## t03-phase2-loop · 从循环恢复数列

源码：[t03-phase2-loop/solve.py](t03-phase2-loop/solve.py)

### 题目

分析循环中的递推关系，生成九个整数。
本题在实验 PDF 中标为选做。

### 思路

初值为 `134`。
第 `index` 项在上一项的基础上减去 `2 * index - 1`，因此相邻差值依次是 `-1`，`-3`，`-5` 等。

### 独立构建与运行

```sh
objdump -d -Mintel --disassemble=phase_2 materials/bomb
make build/t03-phase2.txt
cat build/t03-phase2.txt
```

应得到：

```text
134 133 130 125 118 109 98 85 70
```

### 现场演示

把 134 记作第 0 项。相邻项依次减 1、3、5，前 i 个奇数之和为 i²，因此第 i 项为 `134 - i*i`。用最后一项验证循环边界：第 8 项等于 134 - 64 = 70，包含第 0 项共九个数。

### 完成标准

能够从循环的初始化，更新和终止条件推导出九个数，而不是只复制输出。

## t04-phase3-switch · 跳转表

源码：[t04-phase3-switch/solve.py](t04-phase3-switch/solve.py)

### 题目

分析跳转表，选择一个合法索引和值。
本题属于本仓库对给定 `bomb` 的扩展分析。

### 思路

先确认范围检查，再跟踪跳转表对应的分支。
当前材料中使用一组合法输入 `254 189`。

### 独立构建与运行

```sh
objdump -d -Mintel --disassemble=phase_3 materials/bomb
make build/t04-phase3.txt
cat build/t04-phase3.txt
```

### 现场演示

`sub eax,0xfe` 把首数平移为下标；`cmp eax,0x9` 后的 `ja` 按无符号比较，只允许下标 0 至 9，对应原数 254 至 263。`0x804a218` 是表首，每项是 4 字节的分支地址。选择 254 就取首项，目标分支写入 `0xbd`，十进制是 189。

### 完成标准

能够指出范围检查，跳转表地址和目标分支，并说明为什么该输入能通过。

## t05-phase4-arithmetic · 递归找区间最大值

源码：[t05-phase4-arithmetic/solve.py](t05-phase4-arithmetic/solve.py)

### 题目

根据算术比较和条件跳转，找出两个整数。
本题属于本仓库对给定 `bomb` 的扩展分析。

### 思路

跟踪 `func4` 递归求出的区间最大值及左右扩展后的比较结果，把它们改写成整数约束。
当前材料的输入是 `1 13`。

### 独立构建与运行

```sh
objdump -d -Mintel --disassemble=phase_4 materials/bomb
make build/t05-phase4.txt
cat build/t05-phase4.txt
```

### 现场演示

`func4` 把闭区间一分为二，单元素时直接返回该数，否则取两个递归结果中较大的一个。目标 `0x1c8` 是 456。下标从 0 开始，区间 [1,13] 在下标 3 取得最大值 456；向左增加下标 0 会包含 498，向右增加下标 14 会包含 490。两侧都不能再扩，解释了两个额外的比较。

```sh
objdump -d -Mintel --disassemble=func4 materials/bomb
gdb -batch -ex 'x/36dw 0x804a240' materials/bomb
```

### 完成标准

能够把反汇编中的算术指令和条件跳转翻译成约束，并说明 `1 13` 满足这些约束。

## t06-phase5-chain · 查表次数与累计值

源码：[t06-phase5-chain/solve.py](t06-phase5-chain/solve.py)

### 题目

分析链式计算阶段，找出两个整数。
本题属于本仓库对给定 `bomb` 的扩展分析。

### 思路

跟踪第一个输入经过的循环或跳转路径，再观察第二个输入与累计结果的比较。
当前材料的输入是 `0 48`。

### 独立构建与运行

```sh
objdump -d -Mintel --disassemble=phase_5 materials/bomb
make build/t06-phase5.txt
cat build/t06-phase5.txt
```

### 现场演示

首数与 `0xf` 按位与得到起点。每次把表中读到的数作为下一个下标，并把它加到总和。从 0 开始，读出的值依次是 10、1、2、14、6、15。起点不计，终点计入，恰好六步且和为 48。

```sh
gdb -batch -ex 'x/16dw 0x804c200' materials/bomb
```

### 完成标准

能够沿着代码路径写出中间值，并说明最终比较为什么接受 `0 48`。

## t07-phase6-arguments · 重排链表

源码：[t07-phase6-arguments/solve.py](t07-phase6-arguments/solve.py)

### 题目

分析多参数检查，找出七个整数的排列。
本题属于本仓库对给定 `bomb` 的扩展分析。

### 思路

先确定输入数量和每个参数对应的栈位置，再跟踪范围检查，重复检查和重排后链表节点值的非降序约束。
当前材料的输入是 `5 6 2 7 3 4 1`。

### 独立构建与运行

```sh
objdump -d -Mintel --disassemble=phase_6 materials/bomb
make build/t07-phase6.txt
cat build/t07-phase6.txt
```

### 现场演示

输入先存入局部数组，必须是 1 至 7 且不重复。每个编号表示沿原链表选第几个节点。最终比较的是重排后相邻节点的值，要求前者不大于后者。

| 原编号 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 节点值 | 9 | 3 | 6 | 7 | 0 | 2 | 5 |

按值从小到大读出对应编号，得到 `5 6 2 7 3 4 1`。程序要的是编号，不是排好序的值。

### 完成标准

能够说明七个数如何映射到原链表中的节点，并解释它们为什么满足所有检查。

## 整体检查

完成逐阶段阅读后，再使用下面的命令汇总检查：

```sh
make check
cat build/phase0-6.txt
```

如果要让课程提供的 `bomb` 实际读取七行输入：

```sh
make check-bomb
```

`make check` 核对各题文件；`make check-bomb` 搜索最终成功消息，成功时可能没有显示消息本身。可运行 `./materials/bomb < build/phase0-6.txt` 展示完整回显，确认末尾出现 `Congratulations! You've defused the bomb!`。

`make check-bomb` 只验证当前材料和当前输入的一致性，不替代 `objdump` 和 GDB 的逆向过程。

## 阅读入口

- [附加题目说明](materials/题目_二进制逆向工程.pdf)

- [../../docs/lab04.md](../../docs/lab04.md)：更详细的逐阶段解释。
- [./实验四.pdf](./实验四.pdf)：原始实验要求。
