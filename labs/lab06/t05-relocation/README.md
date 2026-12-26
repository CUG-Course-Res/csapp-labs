# Phase 5（附件扩展）　为什么 call 在 0x10f，重定位却填 0x110？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在服务器的 [Lab 06](../README.md) 目录构建并运行本题（IA-32，GCC 13.3）。本次六题一起指定构建，下面列出本题对应的独立命令。

```sh
make -B build/t05-relocation
./build/t05-relocation
```

```text
UuUHH[[!?
```

[附件题目](../materials/题目_链接与ELF.pdf)中写有十字符 `?K?b[Sl?Q@`，那是另一套示例数据的目标；本套附件沿用往届示例学号 `191220086`，按附件口径验收的输出是上面的 `UuUHH[[!?`。先把两个问题分开检查。原模块缺了几项？恢复后链接器在哪个字段写值？

```sh
readelf -r materials/phase5.o | grep -c R_386_NONE
objdump -M att -dr build/t05-relocation.o
```

第一条输出 `7`。第二条中有这样一处调用。

```asm
10f: e8 fc ff ff ff   call   110 <generate_code+0x21>
     110: R_386_PC32 transform_code
```

`e8` 占一个字节，跟着的四个字节才是相对位移。它们按小端解释为 −4。链接器以字段位置为基准，处理器以下一条指令为基准，二者刚好相差 4 字节。这里的 `110` 是链接前的显示值，实际引用的函数要读下一行的符号名。再看原始数据，才能解释为什么输出长度仍不同。

```sh
objdump -M att -s -j .data materials/phase5.o | grep 191220
```

```text
0100 31393132 32303038 36000000 ffffffff  191220086.......
```

原串在第九位后已经结束。恢复引用不会给逐字符编码循环增加第十位。

## 找出空记录

重定位记录告诉链接器：哪处指令引用了哪个符号，应如何计算那里的数值。`restore_relocations` 把源文件复制到 `data`，把节名 `.rel.text` 和七组三元组交给 [restore_empty_relocations](../tools/elf32.py)。

函数从节头读取 `offset, size, entry_size`，检查每条记录占 8 字节且节长能整除记录长度。按小端序逐条读出两个 32 位字段，存入 `records`。只把第二个字段 `info == 0` 的记录序号放进 `empty`，数量不是七条就报错。

## 把符号名换成索引

`symbols()` 从 `.symtab` 节头的关联字段找到字符串表，逐条读符号。对名字偏移非零的项，读到结尾零为止，用 `result.setdefault(name, symbol_index)` 保存此名称首次出现的索引。

脚本按下表顺序配对 `empty` 中的记录。第一列是指令内待修补字段相对于 `.text` 的偏移，由脚本给定，不是解析器自动推断的。

| `relocation` | `symbol_name` | `relocation_type` |
| --- | --- | --- |
| `0x9a`、`0xab`、`0xdd` | `yAnKQn` | `R_386_32` |
| `0x110` | `transform_code` | `R_386_PC32` |
| `0x15c` | `AycPNh` | `R_386_32` |
| `0x24e` | `encoder` | `R_386_32` |
| `0x263` | `tqdzfNje` | `R_386_32` |

## 写入记录，留下地址给链接器计算

每轮先查 `symbols[symbol_name]`，找不到就报错。将 `symbol_index` 左移 8 位，与类型编号按位或得到 `info`。绝对类型编号为 1，相对类型为 2。

例如第四条缺失记录写入的两个字段是 `0x110` 和 `(transform_code 的索引 << 8) | 2`。写这条记录的文件位置则是 `offset + record_index * 8`，其中 `record_index` 是原表中的序号，不一定为 3。

最后将 `data` 写到 `destination`。链接时，设符号地址为 $S$，待修补位置原有加数为 $A$，位置地址为 $P$，绝对引用写入 $S+A$，相对引用写入 $S+A-P$。本题实际输出为 `UuUHH[[!?`，见[附件版本说明](../details/materials.md)。
