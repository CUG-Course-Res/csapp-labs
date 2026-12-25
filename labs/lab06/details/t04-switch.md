# 跳转表与只读数据

## 先确定每个字母应该进入哪个分支

`patch_switch_table` 读取文件到 `data`，初始化字节串 `cookie = b"SNXGJTCFP"` 和 `output = b"191220086"`。若长度不同就报错，以免 `zip` 静默漏掉较长一侧的字符。

字典 `targets` 的键是目标数字字符的编码，值是能产生该数字的分支偏移。几个字母可以共用同一个分支。

| 数字字符 | 0 | 1 | 2 | 6 | 8 | 9 |
| --- | --- | --- | --- | --- | --- | --- |
| 分支偏移 | `0x106` | `0x10c` | `0xfa` | `0xca` | `0x76` | `0x91` |

## 分开计算写入位置和写入内容

通过 `elf.section(".rodata")` 取出 `offset, size`，将该节复制到 `table`。每轮从 `zip(cookie, output)` 取一对整数 `character, expected`。

1. 从 `character` 减去 `ord("A")` 得到字母序号。每项占 4 字节，表从节内偏移 4 开始，所以 `table_offset = 4 + (character - ord("A")) * 4`。
2. 查询 `targets[expected]`，用 `struct.pack_into("<I", ...)` 把分支偏移按小端四字节写入 `table_offset`。

第一对是 S 和 1。S 排在从零算起的第 18 位，故写入位置为 $4+18×4=76$，即 `0x4c`；写入内容则是 `0x10c`。后面的 X 和 G 都对应 2，各自表项都写 `0xfa`。

九轮结束后将 `table` 放回原切片并保存到 `destination`。程序仍执行原来的分支代码，只改变字母与分支之间的对应关系。

[源码](../t04-switch/) · [实验目录](../README.md)
