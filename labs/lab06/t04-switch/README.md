# Phase 4（附件扩展）　怎样从分支里的常量找到跳转表应填的值？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在服务器的 [Lab 06](../README.md) 目录构建并运行本题（IA-32，GCC 13.3）。本次六题一起指定构建，下面列出本题对应的独立命令。

```sh
make -B build/t04-switch
./build/t04-switch
```

```text
191220086
```

原题禁止改代码节和重定位节。先查原分支是否已经能产生所需字符，再决定表项应该指向哪里。

```sh
objdump -M att -dr materials/phase4.o
```

```asm
 fa: c6 45 f7 32          movb   $0x32,-0x9(%ebp)
10c: c6 45 f7 31          movb   $0x31,-0x9(%ebp)
132: 83 f8 08             cmp    $0x8,%eax
135: 0f 86 14 ff ff ff    jbe    4f <do_phase+0x26>
143: c6 00 00             movb   $0x0,(%eax)
```

两条 `movb` 写同一个局部字节。`0x32` 是字符 2，`0x31` 是字符 1，所以要产生字符 1 就选择偏移 `0x10c` 的分支。再看末尾，计数从 0 到 8，循环结束后写入结尾零。选择不同分支只能改变这九个字符，因此本关按附件沿用的九位示例学号 `191220086` 验收，不按当前学号 `20241003223` 的十一位要求。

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
