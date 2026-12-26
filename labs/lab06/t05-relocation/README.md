# Phase 5（附件扩展）　为什么 call 在 0x10f，重定位却填 0x110？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在 `labs/lab06` 目录构建并运行：

```sh
make -B build/t05-relocation
./build/t05-relocation
```

```text
UuUHH[[!?
```

这是本套附件的验收输出。题目 PDF 里的十字符 `?K?b[Sl?Q@` 来自另一套示例数据，不用于比对本套的九字符附件；本题的原始数据沿用的是示例学号 `191220086`。接下来先数清原文件里缺了几条重定位。

## 先数出七条空记录

```sh
readelf -r materials/phase5.o | grep -c R_386_NONE
objdump -M att -dr build/t05-relocation.o
```

第一条命令输出 `7`。第二条中有这样一处调用：

```asm
10f: e8 fc ff ff ff   call   110 <generate_code+0x21>
     110: R_386_PC32 transform_code
```

`e8` 是调用指令的操作码，占 1 字节；后面从 `0x110` 开始才是四字节位移字段。把字段所在地址 `0x110` 作为基准，是链接器填 `R_386_PC32` 时用的 `P`；而处理器执行这条 `call` 时，是以它的下一条指令地址 `0x114` 作相对基准。字段里原有的 `fc ff ff ff` 等于 −4，正好补上这两个基准相差的 4 字节。重定位表里的 `0x110` 是“字段在 .text 中的偏移”，不是要跳到 `transform_code` 的地址；跳到哪里由符号名和链接器计算。

## 为什么只有九个字符

```sh
objdump -M att -s -j .data materials/phase5.o | grep 191220
```

```text
0100 31393132 32303038 36000000 ffffffff  191220086.......
```

`191220086` 后紧接着零字节，原串在第九位后就结束了。后面的 `do_phase`、`encode_1` 等按 `strlen` 返回的长度逐字符处理，恢复重定位不会给循环增加第十位。这正是本套附件只按九字符口径输出 `UuUHH[[!?` 的原因。

## 七条空记录分别对应哪个符号

先看 [patch.py](patch.py) 的 `restore_relocations`：它把源文件复制到 `data`，把 `.rel.text` 和七组三元组交给 [restore_empty_relocations](../tools/elf32.py)。函数读节头取得 `offset, size, entry_size`，检查每条记录占 8 字节，再找出 `info == 0` 的“空”记录；数量不是七条就报错。

脚本给定的七组配对如下。第一列是待修补字段相对 `.text` 的偏移，由脚本按反汇编给出，不是解析器自动推断的。

| `relocation` | 符号 | 类型 |
| --- | --- | --- |
| `0x9a`、`0xab`、`0xdd` | `yAnKQn` | `R_386_32` |
| `0x110` | `transform_code` | `R_386_PC32` |
| `0x15c` | `AycPNh` | `R_386_32` |
| `0x24e` | `encoder` | `R_386_32` |
| `0x263` | `tqdzfNje` | `R_386_32` |

例如第四条要写回 `0x110` 和 `transform_code`。`symbols()` 从 `.symtab` 的节头找到字符串表，扫描符号名，再用 `result.setdefault(name, symbol_index)` 记录每个名字第一次出现的索引。脚本把该索引左移 8 位，再与类型号按位或：绝对重定位 `R_386_32` 是 1，相对重定位 `R_386_PC32` 是 2。于是第四条记录的第二个 32 位字段是 `(transform_code 的索引 << 8) | 2`，写入位置为 `offset + record_index * 8`，其中 `record_index` 是它在原记录数组中的序号，不一定等于 3。

链接时，设符号地址为 $S$，待修补位置原有加数为 $A$，位置地址为 $P$：`R_386_32` 写入 $S + A$，`R_386_PC32` 写入 $S + A - P$。按要求恢复这七条记录后，链接器便能生成得到 `UuUHH[[!?` 的程序。

[下一步：Phase 6](../t06-pic/README.md) · [七条记录的写入过程](../details/t05-relocation.md) · [附件版本说明](../details/materials.md) · [实验目录](../README.md)
