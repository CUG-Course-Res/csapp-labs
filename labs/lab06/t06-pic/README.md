# Phase 6（附件扩展）　为什么恢复重定位后还要检查取址函数？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在服务器的 [Lab 06](../README.md) 目录构建并运行本题（IA-32，GCC 13.3）。本次六题一起指定构建，下面列出本题对应的独立命令。

```sh
make -B build/t06-pic
./build/t06-pic
```

```text
a*aTTgg-K
```

先数原文件的空记录，再检查修复后两类引用各自需要什么地址。

```sh
readelf -r materials/phase6.o | grep -c R_386_NONE
readelf -r build/t06-pic.o | grep -E "^000000(0c|92)"
```

```text
8
0000000c  00001a0a R_386_GOTPC       00000000   _GLOBAL_OFFSET_TABLE_
00000092  00001d2b R_386_GOT32X      00000020   yAnKQn
```

第一项参与计算全局偏移表基址，第二项通过表项引用对象。链接器能填入相对距离，但运行时还得有一个已知位置才能把距离换成地址。对比原件和副本中负责取址的函数。

```sh
objdump -M att -d -j .text.__x86.get_pc_thunk.ax materials/phase6.o build/t06-pic.o
```

```asm
0: 90          nop
1: 90          nop
2: 90          nop
3: 90          nop
```

```asm
0: 8b 04 24    mov    (%esp),%eax
3: c3          ret
```

原件四条空操作都没有写 `%eax`。副本从栈顶读出调用后的返回地址，后续计算才有了基准。最后核对 [附件题目](../materials/题目_链接与ELF.pdf) 中的十字符 `?K?b[Sl?Q@` 与本套附件的数据长度。

```sh
objdump -M att -s -j .data materials/phase6.o | grep 191220
```

```text
00a0 31393132 32303038 36000000 ffffffff  191220086.......
```

这里同样只有九位输入。按已确认的示例学号口径，修复后输出的 `a*aTTgg-K` 就是本套附件的验收结果；PDF 的十字符串来自另一套数据，不用于比对本附件。修复取址函数不会改变编码的字符数。

## 先补八条符号引用

位置无关代码（PIC）通过运行时的位置关系访问数据。本题先取得当前代码位置，再定位全局偏移表（GOT），最后通过表项访问对象。

`restore_pic(source, destination)` 将文件复制到 `data`，创建 `elf = Elf32(data)`。它沿用[上一题的记录写法](../t05-relocation/README.md)，按 `.rel.text` 中 `info` 为零的记录顺序，依次填入下列八个字段。数量不符时停止。

| `.text` 内偏移 | 符号 | 类型编号 |
| --- | --- | --- |
| `0x0c`、`0x61` | `_GLOBAL_OFFSET_TABLE_` | `R_386_GOTPC = 10` |
| `0x92`、`0xa8`、`0xcf` | `yAnKQn` | `R_386_GOT32X = 43` |
| `0x119` | `_GLOBAL_OFFSET_TABLE_` | `R_386_GOTPC = 10` |
| `0x11f`、`0x133` | `aQSEth` | `R_386_GOT32X = 43` |

例如第三条引用 `yAnKQn`，将 `0x92` 和 `(符号索引 << 8) | 43` 写入对应空记录。类型 10 用来计算 GOT 基址，类型 43 对应通过 GOT 表项取址的引用，链接器可以进一步优化。

## 再恢复两个取址函数

`thunk` 是完成一小段固定操作的辅助函数。这里 `call` 会把下一条指令的地址压入栈顶，辅助函数读取这个地址，再用 `ret` 返回。若原函数体只剩 NOP，寄存器就得不到后续计算需要的基准。

脚本依次取出两对 `section_name, replacement`：

| 节名 | 四字节内容 | 操作 |
| --- | --- | --- |
| `.text.__x86.get_pc_thunk.ax` | `8b 04 24 c3` | 将栈顶地址值读入 `%eax`，返回 |
| `.text.__x86.get_pc_thunk.bx` | `8b 1c 24 c3` | 将栈顶地址值读入 `%ebx`，返回 |

每轮用 `elf.section(section_name)` 得到文件偏移 `offset` 和节长 `size`。若节长不等于替换字节数就报错，否则覆盖 `data[offset:offset+size]`。两节都恢复后才写出副本。实际输出为 `a*aTTgg-K`，见[附件版本说明](../details/materials.md)。
