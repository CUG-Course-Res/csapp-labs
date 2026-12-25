# 实验六 程序的链接

本实验通过修改和链接可重定位目标文件，观察符号解析，重定位和 ELF 文件结构。
每个阶段单独放在一个 `tNN-` 目录中。阅读时一次只处理一个阶段。

## 环境

从仓库根目录进入实验目录，后续命令均在此执行。整组构建可跳过，单题目标会自行建立输出目录。见 [Makefile](Makefile)。Python 3 处理对象副本，GCC 使用 `-m32 -O2`，第三题用 `-fno-pic` 编译，所有阶段用 `-no-pie` 链接。

```sh
cd labs/lab06
```

本实验必须使用能够运行 32 位 ELF 的 Linux 环境。 SSH 服务器上的构建命令是：

```sh
make clean
make STUDENT_ID=20241003223
```

`materials/*.o` 是题目提供的原始目标文件。程序只把修改后的副本写入 `build/`，不会原地修改 `materials/`。

### 先认识输入和输出

本班要求 phase1、phase2，后四题是扩展。每次只把一个阶段与 `materials/main.o` 链接。先运行以下命令，观察还未链接的对象：

```sh
readelf -h materials/phase1.o
readelf -SW materials/phase1.o
objdump -dr -Mintel materials/phase1.o
```

文件类型 REL 表示可重定位对象，还不能直接运行。节是文件中按用途划分的区域：`.text` 放指令，`.data` 放已初始化的可写数据，`.rodata` 放只读内容。符号表记录名字和定义位置，重定位表告诉链接器哪个字段尚待填入地址。`objdump -dr` 把指令和相关重定位放在一起显示。

下面每题的 make 命令都会先准备 build 中的对象，再生成同名无后缀程序。只有前两题接受自定义学号；替换示例学号时，最后的 `make check STUDENT_ID=你的学号` 也要传相同值。后四题以附件固定数据为准。

## t01-data · 只改静态数据

源码：[t01-data/patch.py](t01-data/patch.py)

### 题目

修改 `phase1.o` 的 `.data` 节，把题目要求的字符串替换成自己的学号。

### 思路

`phase1.o` 的函数已经会调用 `puts`。需要做的只是找到 `.data` 中函数引用的字符串位置，把该区域替换为学号并保留结尾的 `\0`。

### 运行

```sh
make build/t01-data STUDENT_ID=20241003223
./build/t01-data
```

应输出：

```text
20241003223
```

如果要检查补丁只改了数据节：

```sh
readelf -S materials/phase1.o
objdump -s build/t01-data.o
```

### 现场演示

先在 `readelf -S` 中找 `.data` 的文件偏移，再指出脚本中的 `start = 0x9A` 相对于节首，二者相加才是文件位置。脚本保留 100 字节区域，用零补齐，因此学号最多占 99 个 ASCII 字节。输出变化来自 puts 读到的内容变化，不是换了打印函数。

### 完成标准

程序输出自己的学号，原始 `materials/phase1.o` 没有被修改。

## t02-text · 只改代码节

源码：[t02-text/patch.py](t02-text/patch.py)

### 题目

修改 `phase2.o` 的 `.text` 节，让程序输出自己的学号。

### 思路

`.text` 中的 `do_phase` 原本是一段空出的 NOP 区域。补丁程序在这段空间中写入函数序言，学号字符串和跳转指令，再复用目标文件中已有的 `puts` 调用。

### 运行

```sh
make build/t02-text STUDENT_ID=20241003223
./build/t02-text
```

应输出：

```text
20241003223
```

对照反汇编：

```sh
objdump -dr -Mintel materials/phase2.o
objdump -dr -Mintel build/t02-text.o
```

### 现场演示

对照两份反汇编，先找 `.text+0x91` 附近的 NOP（空操作），再找修改后回到 `.text+0x7e` 的跳转。字符串和新指令都放在预留空间中，复用已有输出调用。跳转位移相对于下一条指令计算，所以脚本用目标位置减去 `jump_offset + 5`，5 是这条跳转的字节数。

### 完成标准

链接后的程序输出自己的学号，并且补丁只写入 `build/t02-text.o`。

## t03-symbol · 符号解析

源码：[t03-symbol/main.c](t03-symbol/main.c)

### 题目

通过符号解析为 `phase3.o` 中的 COMMON 数组符号提供已初始化的强定义。

### 思路

`phase3.o` 的代码把输入字符串中的字符作为下标，访问名为 `NQqPQyqUth` 的数组。`t03-symbol/main.c` 定义这个数组，只在题目使用到的字符位置填写目标数字。

### 运行

```sh
make build/t03-symbol
./build/t03-symbol
```

应输出：

```text
191220086
```

查看 COMMON 符号和补丁对象：

```sh
readelf -s materials/phase3.o
readelf -s build/t03-symbol.o
```

### 现场演示

在两份符号表中找 `NQqPQyqUth`。原对象的 `Ndx` 是 `COM`，表示公共符号，并不是 `UND`。补丁提供已初始化数组的定义，链接器据此确定存储位置。展示 `['g'] = '1'`：输入字符的编码是下标，取到的是字符 1，不是数值 1。

### 完成标准

链接器能够解析 `NQqPQyqUth`，程序输出 `191220086`。

## t04-switch · 跳转表与只读数据

源码：[t04-switch/patch.py](t04-switch/patch.py)

### 题目

修改 `phase4.o` 的 `.rodata` 跳转表，使 cookie `SNXGJTCFP` 经过 switch 分支后得到目标字符串 `191220086`。

### 思路

程序先把 cookie 中的字母转换为跳转表下标，再跳到不同的代码分支写入数字。补丁只重写与 cookie 字符相关的表项，不修改原始 `.text`。

### 运行

```sh
make build/t04-switch
./build/t04-switch
```

应输出：

```text
191220086
```

查看跳转表所在的节：

```sh
readelf -S materials/phase4.o
objdump -s build/t04-switch.o
```

### 现场演示

以第一个字符 S 为例：相对 A 的下标为 18。表在节内从 4 开始，每项 4 字节，所以位置为 `4 + 18 × 4 = 76 = 0x4c`。脚本把这一项指向写出字符 1 的分支（节内值 `0x10c`）。其余字符同理，保留代码和重定位表。

### 完成标准

程序输出 `191220086`，并且修改对象文件中的 `.rodata` 表项能够正常链接。

## t05-relocation · 恢复七条重定位

源码：[t05-relocation/patch.py](t05-relocation/patch.py)

### 题目

恢复 `phase5.o` 的 `.rel.text` 中被清零的 7 条重定位记录。

### 思路

每条 ELF32 `REL` 记录包含偏移和符号信息。补丁按照反汇编中出现的地址和符号，分别恢复 `R_386_32` 与 `R_386_PC32`。

### 运行

```sh
make build/t05-relocation
./build/t05-relocation
```

当前随附目标文件的实际输出是：

```text
UuUHH[[!?
```

检查重定位记录：

```sh
readelf -r materials/phase5.o
readelf -r build/t05-relocation.o
```

### 现场演示

用 `objdump -dr -Mintel build/t05-relocation.o` 找 `transform_code`。调用从 `.text+0x10f` 开始，第一个字节是操作码，后四字节才是要填的相对位移，因此记录偏移是 `0x110`。`R_386_PC32` 表示相对引用，其余六处 `R_386_32` 为绝对引用。对照原件与副本的 `.rel.text`，数清七条空记录被替换，而非新增七条。

### 完成标准

7 条空重定位记录被恢复，链接后的程序能够运行到结束。

## t06-pic · 位置无关代码

源码：[t06-pic/patch.py](t06-pic/patch.py)

### 题目

恢复 `phase6.o` 的 PIC 重定位记录和两个 `get_pc_thunk` 函数。

### 思路

本题需要恢复 8 条 `R_386_GOTPC` 或 `R_386_GOT32X` 记录。两个 thunk 原本被替换为无效内容，需要分别恢复为从栈顶取出返回地址到 `eax` 或 `ebx`，然后返回。

### 运行

```sh
make build/t06-pic
./build/t06-pic
```

当前随附目标文件的实际输出是：

```text
a*aTTgg-K
```

检查 PIC 重定位和 thunk：

```sh
readelf -r materials/phase6.o
readelf -r build/t06-pic.o
objdump -dr -Mintel build/t06-pic.o
```

### 现场演示

位置无关代码（PIC）在装载位置变化时仍能找到所需数据。这里的两个 thunk 是短函数，把调用产生的返回地址分别读入 eax 或 ebx，供后续定位全局偏移表（GOT）。在 `.rel.text` 中找三处 `R_386_GOTPC` 和五处 `R_386_GOT32X` 修复：前者用于定位表，后者用于引用表项。最后核对两个 thunk 已不再是一串 NOP。

### 完成标准

8 条 PIC 重定位记录和两个 thunk 都被恢复，链接后的程序能够运行到结束。

## 材料版本说明

PDF 写的是 `?K?b[Sl?Q@`（10 字符），随附对象中是 `191220086`（9 字符）。编码循环按 strlen 处理原字符串，不会凭空生成第十个字符。演示时应区分“按附件恢复并通过检查”和“匹配 PDF 字符串”；这里只能确认前者。详见[材料版本冲突](../../docs/lab06.md#材料版本冲突)。

## 整体检查

完成逐阶段阅读后，再使用下面的命令一次性回归：

```sh
make inspect
make check
```

`make inspect` 只打印原始 ELF32 文件的节表。`make check` 只做汇总检查，不替代上面的逐题步骤。

## 阅读入口

- [附加题目说明](materials/题目_链接与ELF.pdf)

- [../../docs/lab06.md](../../docs/lab06.md)：更详细的逐阶段解释。
- [./实验六.pdf](./实验六.pdf)：原始实验要求。
