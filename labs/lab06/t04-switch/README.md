# Phase 4（附件扩展）　怎样从分支里的常量找到跳转表应填的值？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在 `labs/lab06` 目录构建并运行：

```sh
make -B build/t04-switch
./build/t04-switch
```

```text
191220086
```

phase 4 的验收目标也是附件沿用的九位示例学号 `191220086`；命令和地址都来自这份附件。这一题不能改 `.text` 和重定位节，只能改 `.rodata` 中的跳转表。先找每个目标数字在哪个分支里被写出来。

## 哪些分支写出了目标字符

```sh
objdump -M att -dr materials/phase4.o | sed -n '1,120p'
```

这里只留几段有关的部分：

```asm
  fa: c6 45 f7 32       movb   $0x32,-0x9(%ebp)
 ...
 10c: c6 45 f7 31       movb   $0x31,-0x9(%ebp)
 ...
 132: 83 f8 08          cmp    $0x8,%eax
 135: 0f 86 14 ff ff ff jbe    4f <do_phase+0x26>
 ...
 143: c6 00 00          movb   $0x0,(%eax)
```

两条 `movb` 都写同一个局部字节 `-0x9(%ebp)`：`0x32` 是字符 `2`，`0x31` 是字符 `1`。`0x132` 的循环在计数器不大于 8 时继续，循环结束后在 `0x143` 写入结尾零，所以最多只能输出九个字符。分派到哪个分支，由 `switch` 的跳转表决定；改表项就是改“输入字符 → 写哪一个数字”。它既不会改变分支里常量，也不会增加循环次数，所以这一关按九位示例学号验收，不按当前学号 `20241003223` 的十一位要求。

## 六个目标数字分别要选哪个分支

[patch.py](patch.py) 中的 `targets` 就是从这条对应关系抄下来的：键是目标数字字符的编码，值是能写出该字符的分支地址。

| 目标字符 | 0 | 1 | 2 | 6 | 8 | 9 |
| --- | --- | --- | --- | --- | --- | --- |
| 分支偏移 | `0x106` | `0x10c` | `0xfa` | `0xca` | `0x76` | `0x91` |

脚本同时定义 `cookie = b"SNXGJTCFP"` 和 `output = b"191220086"`。这两个字节串按位置配成九对；比如第一个字母 `S` 要输出 `1`，`X` 和 `G` 都要输出 `2`。长度不一致时脚本会报错，免得 `zip` 悄悄只处理短的一侧。

## 跳转表的表项在 `.rodata` 的哪里

先看 [patch.py](patch.py) 取表的那两行：`offset, size = elf.section(".rodata")`，随后 `table = bytearray(data[offset:offset + size])`。`switch` 的跳转表从 `.rodata` 节内偏移 4 开始，每个字母占一个四字节表项。把字母的 ASCII 编码减去 `ord("A")` 得到它在 26 个字母中的序号，再用

```text
table_offset = 4 + (character - ord("A")) * 4
```

计算写入位置。第一对 `S` 和 `1`：`S` 的序号是 83−65=18，所以位置为 `4 + 18×4 = 76`，即 `0x4c`；写入的值取 `targets["1"]`，是 `0x10c`。

脚本用 `struct.pack_into("<I", table, table_offset, targets[expected])` 按小端写入四字节地址。九组都写完后，把整份 `table` 放回 `data[offset:offset + size]`，再用 `destination.write_bytes(data)` 保存。程序仍然执行原来的分支代码，改变的只是“哪个字符被送到哪个分支”。

[下一步：Phase 5](../t05-relocation/README.md) · [跳转表与只读数据的更多推导](../details/t04-switch.md) · [实验目录](../README.md)
