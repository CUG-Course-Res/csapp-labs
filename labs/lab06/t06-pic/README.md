# Phase 6（附件扩展）　为什么恢复重定位后还要检查取址函数？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在 `labs/lab06` 目录构建并运行：

```sh
make -B build/t06-pic
./build/t06-pic
```

```text
a*aTTgg-K
```

这也是本套附件的验收输出。phase 6 和 phase 5 使用几乎相同的示例数据，区别是它按位置无关代码（PIC）生成。先数清它缺了多少条记录，再看两类引用。

## 八条空记录要补哪两种类型

```sh
readelf -r materials/phase6.o | grep -c R_386_NONE
readelf -r build/t06-pic.o | grep -E "^000000(0c|92)"
```

第一条输出 `8`；补完后，重定位表中可以找到这样的两类引用：

```text
0000000c  00001a0a R_386_GOTPC       00000000   _GLOBAL_OFFSET_TABLE_
00000092  00001d2b R_386_GOT32X      00000020   yAnKQn
```

`R_386_GOTPC` 用来计算全局偏移表（GOT）的基址；`R_386_GOT32X` 再用 GOT 中的表项访问一个对象。链接器只能把相对距离填进字段，运行时还得先知道当前代码在哪里。接下来要检查的就是负责提供这个基准的取址函数。

## 取址函数原来是不是空的

```sh
objdump -M att -d -j .text.__x86.get_pc_thunk.ax materials/phase6.o build/t06-pic.o
```

原文件的函数体只有四个 `90`：

```asm
0: 90          nop
1: 90          nop
2: 90          nop
3: 90          nop
```

副本里是：

```asm
0: 8b 04 24    mov    (%esp),%eax
3: c3          ret
```

`call` 会把下一条指令的地址压到栈顶，这个 thunk 把它取进 `%eax` 后返回；后续用 GOT 相对寻址时，`%eax` 才有了基准。原来的四个 NOP 没有写任何寄存器。另一个 `.text.__x86.get_pc_thunk.bx` 同样可由 `8b 1c 24 c3` 恢复，把地址读入 `%ebx`。

## 八个字段各写什么

`restore_pic` 先用 [上一题的 `restore_empty_relocations`](../tools/elf32.py) 填入下面八条。类型 `10` 是 `R_386_GOTPC`，`43` 是 `R_386_GOT32X`；第二个字段仍然是 `(符号索引 << 8) | 类型`。

| `.text` 内偏移 | 符号 | 类型 |
| --- | --- | --- |
| `0x0c`、`0x61` | `_GLOBAL_OFFSET_TABLE_` | `R_386_GOTPC = 10` |
| `0x92`、`0xa8`、`0xcf` | `yAnKQn` | `R_386_GOT32X = 43` |
| `0x119` | `_GLOBAL_OFFSET_TABLE_` | `R_386_GOTPC = 10` |
| `0x11f`、`0x133` | `aQSEth` | `R_386_GOT32X = 43` |

随后脚本对 `.text.__x86.get_pc_thunk.ax` 和 `.text.__x86.get_pc_thunk.bx` 两节分别检查长度，必须等于四字节，再用 `data[offset:offset + size] = replacement` 覆盖。两处都恢复后才写出副本。少了任何一个 thunk，剩下的 GOT 相对地址计算都缺少它需要的当前指令位置。

## 为什么输出只有九位

```sh
objdump -M att -s -j .data materials/phase6.o | grep 191220
```

```text
00a0 31393132 32303038 36000000 ffffffff  191220086.......
```

附件里的输入仍是九字符的 `191220086`，尾部紧接零字节。编码函数用 `strlen` 求出长度并逐字符原位处理，所以补回 `thunk` 不会增加第十个字符。按本套附件的口径，修复后输出 `a*aTTgg-K` 即为通过；PDF 中的十字符 `?K?b[Sl?Q@` 是另一套示例数据的目标，不用于比对本附件。

[上一步：Phase 5](../t05-relocation/README.md) · [更细的 GOT 和 thunk 过程](../details/t06-pic.md) · [附件版本说明](../details/materials.md) · [实验目录](../README.md)
