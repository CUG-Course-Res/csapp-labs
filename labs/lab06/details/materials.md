# 两个学号同时出现时，该按哪一个验收？

在 `labs/lab06` 先读附件里的字符串：

```sh
objdump -M att -s -j .data materials/phase5.o | grep 191220
objdump -M att -s -j .data materials/phase6.o | grep 191220
```

两条输出分别以 `0100` 和 `00a0` 开头，内容都是：

```text
31393132 32303038 36000000 ffffffff  191220086.......
```

`191220086` 后面紧跟零字节，说明这里的原始字符串只有九位。`phase5.o`、`phase6.o` 都沿用这个示例学号；题目 [PDF](../materials/题目_链接与ELF.pdf) 里那句 `?K?b[Sl?Q@` 是另一套示例数据的目标，不用于比对本套附件。

## 为什么恢复完引用仍只有九位

`phase5.o` 的 `encode_1` 先调用 `strlen`，把长度存到 `-0x10(%ebp)`，然后才进入循环：

```asm
137: e8 fc ff ff ff   call   strlen
     138: R_386_PC32 strlen
...
1a6: mov    -0xc(%ebp),%eax
1a9: cmpl   -0x10(%ebp),%eax
1ac: jl     14b <encode_1+0x20>
```

`-0xc(%ebp)` 是下标，比较的是 `strlen` 返回的长度。循环逐字节读入字符、变换后写回同一位置，既没有追加字节，也没有推入新字符。`phase6.o` 采用相同的结构，只是换成 PIC 的地址方式。恢复重定位和载入 thunk 只改变“怎么找到数据、函数”，不会把长度从 9 改成 10。

## `191220086` 和 `20241003223` 是什么关系

phase 3 的循环边界是 `cmp $0x8` 后 `jbe`，phase 4 的跳转表也按九个字符安排；这两题的输出都来自附件里沿用的九位示例学号 `191220086`：对照 [phase 3 的补丁](../t03-symbol/main.c)和 [phase 4 的补丁](../t04-switch/patch.py)可以读到这张映射。phase 1、phase 2 的字符串可以由我们的补丁直接写入，所以按 `STUDENT_ID ?= 20241003223` 输出当前学号。两串数字来源不同，都合法，不要求统一成同一个值。phase 5 的七条记录怎样恢复见 [t05-relocation.md](t05-relocation.md)，phase 6 的八条记录和两个 thunk 见 [t06-pic.md](t06-pic.md)。

[回到 phase 5](../t05-relocation/README.md) · [回到 phase 6](../t06-pic/README.md) · [实验目录](../README.md)
