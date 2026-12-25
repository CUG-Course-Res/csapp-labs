# 位置无关代码

位置无关代码通过 `get_pc_thunk` 把栈顶返回地址读入 `eax` 或 `ebx`，再定位全局偏移表（GOT）。`R_386_GOTPC` 用于计算 GOT 基址，`R_386_GOT32X` 用于访问相应表项。

[附件与题目版本差异](materials.md)

[源码](../t06-pic/) · [实验目录](../README.md)
