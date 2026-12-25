# 实验六 程序的链接

将各阶段目标文件分别与 `main.o` 链接，观察数据、指令和符号引用如何决定程序输出。

[实验题目](实验六.pdf) · [构建规则](Makefile)

## Quick Start

在本实验目录按题选择一条命令，直接运行已有程序。

1. 只改静态数据

```sh
./build/t01-data
```

2. 只改代码节

```sh
./build/t02-text
```

3. 符号解析

```sh
./build/t03-symbol
```

4. 跳转表与只读数据

```sh
./build/t04-switch
```

5. 恢复七条重定位

```sh
./build/t05-relocation
```

6. 位置无关代码

```sh
./build/t06-pic
```

## 题解概览

1. phase1 替换 `.data` 中的字符串。 [源码](t01-data/) · [推导](details/t01-data.md)

2. phase2 在 `.text` 中复用已有输出调用。 [源码](t02-text/) · [推导](details/t02-text.md)

3. phase3 通过同名定义解析映射数组。 [源码](t03-symbol/) · [推导](details/t03-symbol.md)

4. phase4 修改 `.rodata` 中的跳转表。 [源码](t04-switch/) · [推导](details/t04-switch.md)

5. phase5 恢复 7 条重定位记录。 [源码](t05-relocation/) · [推导](details/t05-relocation.md)

6. phase6 恢复 8 条 PIC 重定位和两个 thunk。 [源码](t06-pic/) · [推导](details/t06-pic.md)

最后两题的实际输出与 PDF 不同，见[附件版本说明](details/materials.md)。
