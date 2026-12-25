# 恢复七条重定位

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

最后将 `data` 写到 `destination`。链接时，设符号地址为 $S$，待修补位置原有加数为 $A$，位置地址为 $P$，绝对引用写入 $S+A$，相对引用写入 $S+A-P$。本题实际输出为 `UuUHH[[!?`，见[附件版本说明](materials.md)。

[源码](../t05-relocation/) · [实验目录](../README.md)
