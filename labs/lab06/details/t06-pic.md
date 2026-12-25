# 位置无关代码

## 先补八条符号引用

位置无关代码（PIC）通过运行时的位置关系访问数据。本题先取得当前代码位置，再定位全局偏移表（GOT），最后通过表项访问对象。

`restore_pic(source, destination)` 将文件复制到 `data`，创建 `elf = Elf32(data)`。它沿用[上一题的记录写法](t05-relocation.md)，按 `.rel.text` 中 `info` 为零的记录顺序，依次填入下列八个字段。数量不符时停止。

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
| `.text.__x86.get_pc_thunk.ax` | `8b 04 24 c3` | 将栈顶地址值读入 `eax`，返回 |
| `.text.__x86.get_pc_thunk.bx` | `8b 1c 24 c3` | 将栈顶地址值读入 `ebx`，返回 |

每轮用 `elf.section(section_name)` 得到文件偏移 `offset` 和节长 `size`。若节长不等于替换字节数就报错，否则覆盖 `data[offset:offset+size]`。两节都恢复后才写出副本。实际输出为 `a*aTTgg-K`，见[附件版本说明](materials.md)。

[源码](../t06-pic/) · [实验目录](../README.md)
