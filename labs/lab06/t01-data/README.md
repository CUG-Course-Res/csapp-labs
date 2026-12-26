# Phase 1（2.1 必做）　为什么只改数据就能改变输出？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在服务器的 [Lab 06](../README.md) 目录构建并运行本题（IA-32，GCC 13.3）。以下命令、反汇编和比较结果在 2026-12-26 的 SSH 复核中重新确认，链接后的程序只输出 `20241003223` 和换行。老师的第 2.1 题要求只修改 `materials/phase1.o` 的 `.data` 节，与原始 `materials/main.o` 链接后只输出学号。[Makefile](../Makefile) 调用本题的 `patch.py` 读取原件，将修改写到 `build/t01-data.o`，再把这个副本和 `materials/main.o` 链接成 `build/t01-data`。

```sh
make -B build/t01-data
./build/t01-data
```

```text
20241003223
```

输出只有默认学号一行。如何确认其余节未被改动？比较链接前的两个目标文件，避免把链接器生成的内容算进修改范围。

```sh
readelf -SW materials/phase1.o
wc -c materials/phase1.o build/t01-data.o
cmp -l materials/phase1.o build/t01-data.o | sed -n '1p;$p'
```

两个文件都是 1552 字节。节表中 `.data` 的文件偏移为 `0x60`，大小为 `0x164`。下面是 `cmp` 的首末两条差异记录。

```text
 251 144  62
 350 105   0
```

第一列从 1 开始计数，后两列是原件和副本的八进制字节值。换成从 0 开始的文件偏移，差异全部位于 250 至 349，落在 `.data` 的 96 至 451 范围内。这次复核的 `cmp -l` 共给出 99 条差异记录，没有一条越出 `.data`。

学号是从哪里传给输出函数的？先看原模块。`-r` 把重定位记录放在对应指令下方，能看出链接器还要补什么。

```sh
objdump -M att -dr materials/phase1.o
readelf -SW materials/phase1.o | grep " .data "
```

```asm
6: b8 9a 00 00 00   mov    $0x9a,%eax
   7: R_386_32 .data
b: 83 ec 0c         sub    $0xc,%esp
e: 50               push   %eax
f: e8 fc ff ff ff   call   10 <do_phase+0x10>
   10: R_386_PC32 puts
```

`puts` 接收字符串地址。`push %eax` 传入的值来自偏移 6 的 `mov`，而偏移 7 正好是立即数字段的开头。`R_386_32` 要求链接器把 `.data` 的地址加到原有的 `0x9a` 上。再查节表，`.data` 的文件偏移为 `0x60`，大小为 `0x164`。因此该字符串在文件中从 `0x60 + 0x9a = 0xfa` 开始。接下来就能对照脚本检查它写的是哪一段。

## 从文件头找到数据节

`patch_student_id(source, destination, student_id)` 先读取 `source` 的全部字节，复制到可修改的 `bytearray data`。`Elf32(data)` 只负责解释这些字节，不会把整个文件当作字符串搜索。

1. [解析器](../tools/elf32.py) 检查 ELF 标识、32 位类别和小端序，再从文件头读取节头表起点 `section_offset`、每项长度 `section_size`、项数 `section_count` 和节名字符串表索引 `string_index`。
2. 对每个 `index`，从 `section_offset + index * section_size` 读一个节头，存入 `sections`。节头第一个字段是名字在字符串表中的偏移。沿该偏移读到零字节，就得到 `names` 中的节名。
3. `elf.section(".data")` 按名字找到节头，将下标 4、5 的字段作为文件偏移 `offset` 和节长 `size` 返回。脚本复制 `data[offset:offset+size]` 到 `section`。

## 只替换 100 字节

原函数已有输出调用，字符串起点相对数据节为 `start = 0x9A`，即十进制 154。它在文件中的位置是 `offset + 154`，不是文件第 154 字节。

将 `student_id` 按 ASCII 编码为 `encoded`。长度超过 99 就报错；否则用零字节在右侧补齐到 100 字节，覆盖 `section[start:start+100]`。例如三个字符需要补 97 个零，首个零就是字符串结束标记。

把整个 `section` 写回 `data` 的原切片，再由 `destination.write_bytes(data)` 保存副本。等长替换不会移动后续节，与 `main.o` 链接后原输出函数读到的就是新字符串。
