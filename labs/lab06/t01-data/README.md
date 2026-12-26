# Phase 1（2.1 必做）　只改数据，怎样改掉输出？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

题目 2.1 只允许改 `materials/phase1.o` 的 `.data` 节；改完与 `materials/main.o` 链接，程序必须只输出学号 `20241003223`。`.data` 是存放读写数据的地方，不能直接当代码执行。先别急着改字节：我们得先找到输出函数究竟从 `.data` 的哪个地址读字符串。

## 先反汇编：字符串地址是怎样算出来的

```sh
objdump -M att -dr materials/phase1.o
```

`-d` 是反汇编，`-r` 表示把重定位记录印在它要修改的字段下面。`do_phase` 的关键几条是：

```asm
   0: 55                    push   %ebp
   1: 89 e5                 mov    %esp,%ebp
   3: 83 ec 08              sub    $0x8,%esp
   6: b8 9a 00 00 00        mov    $0x9a,%eax
                             7: R_386_32    .data
   b: 83 ec 0c              sub    $0xc,%esp
   e: 50                    push   %eax
   f: e8 fc ff ff ff        call   10 <do_phase+0x10>
                             10: R_386_PC32 puts
  14: 83 c4 10              add    $0x10,%esp
  17: 90                    nop
  18: c9                    leave
  19: c3                    ret
```

看第 6 行的 `mov $0x9a,%eax`。在还没有链接的 `.o` 里，这个立即数**不是最终地址**：它下面的 `7: R_386_32 .data` 表示，链接器要把“`.data` 节的最终地址加上字段里原有的 `0x9a`”写入这个四字节字段。这条记录指向的字段从节内偏移 7 开始，覆盖第 6 行指令末尾的 `9a 00 00 00`。`R_386_32` 的含义就是绝对地址、加数为原字段内容。

链接完成之后，`%eax` 就是“`.data` 节起始位置后 0x9a 字节”的地址。接下来的 `push %eax` 把这个地址作为参数传给 `puts`；`R_386_PC32 puts` 也是由链接器填上相对 `puts` 的调用位移。`add $0x10,%esp` 清理传参占用的栈，`leave; ret` 结束函数。也就是说，**程序打印的内容完全由 `.data + 0x9a` 这个地址开始、以零结尾的字节决定**。

## 把节内偏移换成文件偏移

接着看 `.data` 在文件里住在哪里：

```sh
readelf -SW materials/phase1.o | grep ' .data '
```

```text
  [ 3] .data    PROGBITS    00000000 000060 000164 00  WA  0   0 32
```

这行的列分别是：编号、节名、类型、**`Addr`**（链接后的地址，`.o` 里还是 0）、**`Off`**（在文件中的起始字节）、**`Size`**（节长度）、表项大小、标志（`WA` 表示可写、要分配空间）等。这里要用的是：

- `Off = 0x60`：`.data` 从文件的第 96 字节开始。
- `Size = 0x164`：它占 0x164 = 356 字节，范围是 0x60 到 0x60 + 0x164 - 1，即 96 到 451。

前面已经知道目标字符串在**节内**偏移 `0x9a`，所以它在文件中的起点是

```text
0x60 + 0x9a = 0xfa
```

**不要直接把文件第 0x9a 字节当字符串**：`0x9a` 是相对 `.data` 起点的偏移，`.data` 本身从文件的 `0x60` 才开始。

## 要写多少字节，写什么

从 `0xfa` 开始，原文件给这串文字留了 100 字节，即 `0xfa` 到 `0x15d`。这也就是下面要整块覆盖的长度：先放 11 个 ASCII 数字 `20241003223`，剩下的位置全部填零。零的作用是告诉 `puts` 字符串在哪里结束；如果只写数字不补零，`puts` 会继续读取后面的垃圾字节。

`100` 字节没有越出 `.data`（结束位置是 0x15d，节到 0x1c3 才结束）。等长替换还保证后面别的数据、其它节的位置都不动。把这个推导写进 [patch.py](patch.py) 时，它做的正是：

```python
offset, size = elf.section(".data")
section = bytearray(data[offset:offset + size])
start = 0x9A
section[start:start + 100] = encoded.ljust(100, b"\0")
```

`start` 是节内偏移，`offset + start` 才是文件偏移；`ljust(100, b"\0")` 把学号后面的位置补零。脚本先复制源文件，只把 `.data` 这一份副本改掉再写回，原文件 `materials/phase1.o` 保持不动。

## 改完以后怎样确认

```sh
make -B build/t01-data
./build/t01-data
```

`make` 会调用 `patch.py` 生成 `build/t01-data.o`，再把它和 `materials/main.o` 链接成 `build/t01-data`。输出只有：

```text
20241003223
```

只看到这行还不够放心：题目限定的修改范围也要核对。直接比较链接前的两个目标文件（不要拿最终可执行文件比，链接器会加入自己的内容）：

```sh
wc -c materials/phase1.o build/t01-data.o
cmp -l materials/phase1.o build/t01-data.o | sed -n '1p;$p'
cmp -l materials/phase1.o build/t01-data.o | wc -l
```

两个文件都是 1552 字节。`cmp -l` 的每一行是“从 1 开始数的字节号、原文件该字节的八进制值、副本该字节的八进制值”，只列出不相同的字节：首行 `251 144 62`、末行 `350 105 0`，共 99 条。把字节号减一换成从 0 开始的偏移，就是 250 到 349；这和 `0xfa` 到 `0x15d` 的 100 字节覆盖区完全吻合，也全部落在 `.data` 的 96–451 之内。`.data` 之外没有变化，文件长度也没变。

[下一步：Phase 2](../t02-text/README.md) · [更细的 ELF 节定位过程](../details/t01-data.md) · [实验目录](../README.md)
