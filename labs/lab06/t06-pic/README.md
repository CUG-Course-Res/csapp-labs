# Phase 6（附件扩展）　为什么恢复重定位后还要检查取址函数？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

phase 6 的源码和 phase 5 几乎相同，但它是用 `-fPIC` 编译的（position-independent code，位置无关代码）。要改的是那八条被清零的重定位，以及两个被写成 `NOP` 的取址函数。链接后应输出这套附件示例学号 `191220086` 对应的 `a*aTTgg-K`；PDF 的十字符 `?K?b[Sl?Q@` 是另一套示例数据的目标。

## 先用 `readelf` 看缺了多少条记录

```sh
readelf -r materials/phase6.o | grep -c R_386_NONE
```

输出 `8`。和 phase 5 一样，一行重定位记录由 `r_offset` 和 `r_info` 两个 32 位字段组成；`R_386_NONE`（类型 0）表示这两字段全是零，链接器看到它就什么都不做。这里本应填的是两种类型的引用：

- `R_386_GOTPC`（类型编号 `10`）：告诉链接器把“GOT 基址相对当前指令位置的位移”写进字段。GOT 是全局偏移表，里面装着各个全局对象或函数最终落在哪里。
- `R_386_GOT32X`（类型编号 `43`）：用在“从 GOT 里取某个符号的地址”的指令上；它要求链接器填这个符号在 GOT 中的位置。后接的 `-X` 是 i386 上可以由链接器优化的形式，本质仍是按 GOT 取地址。

两者的共同点是：**都要相对“现在正在执行的指令地址”来算**。这正是 PIC 的核心——代码不知道自己会被加载到哪，只能先用当前地址当基准。接下来就得找“谁把当前地址提供给了寄存器”。

## 八个字段各自对应哪个符号

在 `objdump -M att -dr materials/phase6.o` 里，被清零的位置只剩一个全零的基址/位移。对照函数体里的访问对象、`readelf -sW` 的符号表和同一函数里仍然保留的其他重定位，可以得到下面八条：

| `.text` 内偏移 | 符号 | 类型 | 编号 |
|---:|---|---|---:|
| `0x0c`、`0x61` | `_GLOBAL_OFFSET_TABLE_` | `R_386_GOTPC` | 10 |
| `0x92`、`0xa8`、`0xcf` | `yAnKQn` | `R_386_GOT32X` | 43 |
| `0x119` | `_GLOBAL_OFFSET_TABLE_` | `R_386_GOTPC` | 10 |
| `0x11f`、`0x133` | `aQSEth` | `R_386_GOT32X` | 43 |

和 phase 5 一样，写记录时第二个字是 `(符号索引 << 8) | 类型`。比如 `0x92` 那项要引用 `yAnKQn`，它的符号索引是 `0x1d`，于是 `r_info = (0x1d << 8) | 43 = 0x1d2b`，`r_offset` 是 `0x92`。其余几项按表中的符号分别去 `readelf -sW` 的 `Num` 列查索引。记录仍占原来八个 `R_386_NONE` 的槽位，不是在表尾追加。

## 看调用处：`R_386_GOTPC` 要的基准从哪里来

把 `build/t06-pic.o` 完整链接前，先看修好后一个函数开头：

```asm
  58: 55                    push   %ebp
  59: 89 e5                 mov    %esp,%ebp
  5b: e8 fc ff ff ff        call   5c <transform_code+0x4>
                             5c: R_386_PC32 __x86.get_pc_thunk.ax
  60: 05 01 00 00 00        add    $0x1,%eax
                             61: R_386_GOTPC _GLOBAL_OFFSET_TABLE_
  65: 8b 90 00 00 00 00     mov    0x0(%eax),%edx
                             67: R_386_GOT32X yAnKQn
```

`call` 在 `0x5b`，下一条指令在 `0x60`；它把 `0x60` 压栈。thunk 返回后 `%eax` 等于这个 `0x60`。`R_386_GOTPC` 的字段在 `0x61`，字段里的加数是 `1`，所以链接器写入 `GOT + 1 − 0x61 = GOT − 0x60`。`add` 把这两个数相加，`%eax` 就成了 GOT 的基准地址。下一条 `mov 0x0(%eax),%edx` 则改成取 GOT 里 `yAnKQn` 那一项：`0x67` 处的 `R_386_GOT32X` 记录告诉链接器要填哪个 GOT 项，最后 `edx` 里才是 `yAnKQn` 的地址。代码不需要直接写死任何一个最终地址。

## 两个取址函数原来是四个 NOP

看这两个节各自只有四字节：

```sh
objdump -M att -d -j .text.__x86.get_pc_thunk.ax materials/phase6.o
objdump -M att -d -j .text.__x86.get_pc_thunk.bx materials/phase6.o
```

两个函数体都是 `90 90 90 90`，也就是四条 `nop`，不往任何寄存器里写东西。于是上面那个 `call` 虽然把返回地址压进了栈，却没有代码把它取出来给 `%eax` 或 `%ebx`；后一条 `add` 便没有正确基准。

正确的函数体是四字节：

```asm
; .text.__x86.get_pc_thunk.ax
0: 8b 04 24     mov    (%esp),%eax
3: c3           ret

; .text.__x86.get_pc_thunk.bx
0: 8b 1c 24     mov    (%esp),%ebx
3: c3           ret
```

`(%esp)` 是栈顶，`call` 已经在那里放了返回地址（也就是“调用后的指令地址”）；`mov (%esp), %eax` 把这个地址读入 `%eax`，`ret` 再跳回调用点。`bx` 版本只是把目标寄存器换成 `%ebx`。因此**重定位表恢复的是“要填多远”，这两个 thunk 恢复的是“从哪儿开始量”**，两样缺一不可。

`patch.py` 先用 `restore_empty_relocations` 写回八条记录，再按节名找 `.text.__x86.get_pc_thunk.ax` 和 `.text.__x86.get_pc_thunk.bx`，确认长度都是四字节，最后覆盖 `8b 04 24 c3` 和 `8b 1c 24 c3`。八条记录对应的 `.text` 仍是原来的地址，代码节没有重新编译。

## 验证

```sh
make -B build/t06-pic
./build/t06-pic
```

```text
a*aTTgg-K
```

再执行 `readelf -r build/t06-pic.o | grep -c R_386_NONE`，结果应为 `0`。`objdump -s -j .data materials/phase6.o` 里仍是九字符 `191220086` 后接零；编码函数用 `strlen` 循环，不会因为补了 thunk 或重定位而增加字符。按本套附件的示例学号口径，输出 `a*aTTgg-K` 即通过。

[上一步：Phase 5](../t05-relocation/README.md) · [更细的 GOT 和 thunk 过程](../details/t06-pic.md) · [附件版本说明](../details/materials.md) · [实验目录](../README.md)
