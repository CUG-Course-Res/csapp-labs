# 只改静态数据

## 从文件头找到数据节

`patch_student_id(source, destination, student_id)` 先读取 `source` 的全部字节，复制到可修改的 `bytearray data`。`Elf32(data)` 只负责解释这些字节，不会把整个文件当作字符串搜索。

1. [解析器](../tools/elf32.py) 检查 ELF 标识、32 位类别和小端序，再从文件头读取节头表起点 `section_offset`、每项长度 `section_size`、项数 `section_count` 和节名字符串表索引 `string_index`。
2. 对每个 `index`，从 `section_offset + index * section_size` 读一个节头，存入 `sections`。节头第一个字段是名字在字符串表中的偏移。沿该偏移读到零字节，就得到 `names` 中的节名。
3. `elf.section(".data")` 按名字找到节头，将下标 4、5 的字段作为文件偏移 `offset` 和节长 `size` 返回。脚本复制 `data[offset:offset+size]` 到 `section`。

## 只替换 100 字节

原函数已有输出调用，字符串起点相对数据节为 `start = 0x9A`，即十进制 154。它在文件中的位置是 `offset + 154`，不是文件第 154 字节。

将 `student_id` 按 ASCII 编码为 `encoded`。长度超过 99 就报错；否则用零字节在右侧补齐到 100 字节，覆盖 `section[start:start+100]`。例如三个字符需要补 97 个零，首个零就是字符串结束标记。

把整个 `section` 写回 `data` 的原切片，再由 `destination.write_bytes(data)` 保存副本。等长替换不会移动后续节，与 `main.o` 链接后原输出函数读到的就是新字符串。

[源码](../t01-data/) · [实验目录](../README.md)
