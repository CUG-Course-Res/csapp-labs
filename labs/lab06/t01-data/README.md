# Phase 1（2.1 必做）　只改数据，怎样改掉输出？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在 `labs/lab06` 目录构建并运行这一题：

```sh
make -B build/t01-data
./build/t01-data
```

```text
20241003223
```

输出只有这一行。题目 2.1 限定只改 `materials/phase1.o` 的 `.data` 节；[Makefile](../Makefile) 用本题的 [patch.py](patch.py) 生成 `build/t01-data.o`，再与 `materials/main.o` 链接成 `build/t01-data`。下面先确认改动范围，再追查这个字符串的地址。

## 改动真的只在 `.data` 里吗

先比较链接前的两个目标文件，避免把链接器生成的内容算进修改范围：

```sh
readelf -SW materials/phase1.o | grep ' .data '
wc -c materials/phase1.o build/t01-data.o
cmp -l materials/phase1.o build/t01-data.o | sed -n '1p;$p'
cmp -l materials/phase1.o build/t01-data.o | wc -l
```

`.data` 的节头显示文件偏移 `000060`、大小 `000164`；两个文件都是 1552 字节。`cmp -l` 的首末两行是：

```text
 251 144   62
 350 105    0
```

第一列从 1 开始计数，后两列是原件和副本的八进制字节值。换成从 0 开始的偏移，差异落在 250 到 349；`cmp -l` 一共给出 99 条差异记录。`.data` 的范围是 `0x60` 到 `0x60 + 0x164 - 1`，即 96 到 451。**所有改动都在数据节里**，文件长度也没有变化。

## 输出函数从哪里拿到字符串地址

在原始目标文件里查 `do_phase` 的调用准备；[ELF32 解析器](../tools/elf32.py)的 `section()` 提供 `.data` 的 `offset` 和 `size`：

```sh
objdump -M att -dr materials/phase1.o
```

保留和字符串地址有关的几条：

```asm
  6: b8 9a 00 00 00   mov    $0x9a,%eax
     7: R_386_32 .data
  ...
  f: e8 fc ff ff ff   call   10 <do_phase+0x10>
    10: R_386_PC32 puts
```

`R_386_32` 表示要在这一字段上填入 `.data` 的链接地址加上加数 `0x9a`。所以 `%eax` 最终指向“.data 起点后 0x9a 字节”，而不是文件第 0x9a 字节。`.data` 在文件里的起点是 `0x60`，把两个数相加：`0x60 + 0x9a = 0xfa`。字符串从这里开始，`push %eax` 随后把它作为 `puts` 的参数。

## patch 改的是哪 100 个字节

[脚本](patch.py) 先读入整个 ELF，再取出 `.data` 的副本，起点直接写为 `start = 0x9A`：

```python
offset, size = elf.section(".data")
section = bytearray(data[offset:offset + size])
start = 0x9A
section[start:start + 100] = encoded.ljust(100, b"\0")
```

`encoded` 是学号的 ASCII 字节。脚本拒绝超过 99 字节的学号，其余位置用零字节补到 100 字节；这里的 100 字节正好是文件里的 `0xfa` 到 `0x15d`，也就是上面 99 条差异记录所在的 250 到 349。修改后的节被写回原长度的切片，因此文件长度不变，后面的节也不会移动。重新链接后，`puts` 从同一地址读到新的终止零，输出就变成 `20241003223`。

[下一步：Phase 2](../t02-text/README.md) · [更细的 ELF 节定位过程](../details/t01-data.md) · [实验目录](../README.md)
