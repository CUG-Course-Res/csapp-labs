# Phase 2（2.2 必做）　只改代码节，字符串地址从哪里来？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在服务器的 [Lab 06](../README.md) 目录构建并运行本题（IA-32，GCC 13.3）。以下命令、反汇编和比较结果在 2026-12-26 的 SSH 复核中重新确认，链接后的程序只输出 `20241003223` 和换行。老师的第 2.2 题要求只修改 `materials/phase2.o` 的 `.text` 节，与原始 `materials/main.o` 链接后只输出学号。[Makefile](../Makefile) 调用本题的 `patch.py` 读取原件，将修改写到 `build/t02-text.o`，再把这个副本和 `materials/main.o` 链接成 `build/t02-text`。

```sh
make -B build/t02-text
./build/t02-text
```

```text
20241003223
```

输出只有默认学号一行。如何确认其余节未被改动？比较链接前的两个目标文件，避免把链接器生成的内容算进修改范围。

```sh
readelf -SW materials/phase2.o
wc -c materials/phase2.o build/t02-text.o
cmp -l materials/phase2.o build/t02-text.o | sed -n '1p;$p'
```

两个文件都是 1508 字节。节表中 `.text` 的文件偏移为 `0x34`，大小为 `0xd7`。下面是 `cmp` 的首末两条差异记录。

```text
 201 220 350
 249 220   0
```

第一列从 1 开始计数，后两列是原件和副本的八进制字节值。换成从 0 开始的文件偏移，差异全部位于 200 至 248，落在 `.text` 的 52 至 266 范围内。这次复核的 `cmp -l` 共给出 49 条差异记录，没有一条越出 `.text`。

原题限定只能改代码节。既然仍然能打印字符串，就要找到输出调用读取参数的位置，再追踪这个位置由谁写入。下面按节内地址摘录修改后副本的指令。

```sh
objdump -M att -dr build/t02-text.o
```

```asm
81: ff 75 0c          push   0xc(%ebp)
94: e8 00 00 00 00    call   99 <do_phase+0x8>
99: 58                pop    %eax
9a: 05 20 00 00 00    add    $0x20,%eax
b1: 89 45 0c          mov    %eax,0xc(%ebp)
b4: e9 c5 ff ff ff    jmp    7e <kfSvKnbh+0x1d>
```

`0xb1` 的目标操作数和 `0x81` 的源操作数相同。为什么写入指令排在读取指令后面？看 `0xb4`，运行顺序从这里回到 `0x7e`，随后才读取参数。再往前找 `%eax` 的来源，`call` 压入下一条指令的地址，`pop` 取回它，加上 `0x20` 后指向节内 `0xb9`。这恰好是五字节跳转指令之后的字符串起点。

## 在代码节准备函数体

`patch_student_id` 复制源文件到 `data`，通过 `elf.section(".text")` 取得 `offset, size`，再把代码节单独复制到 `text`。脚本用 `start = 0x91` 标记 `do_phase` 的节内起点，在 `code` 中按执行顺序拼装新函数。

目标文件的 `.text+0x7e` 已有一段输出逻辑。它从 `0x0c(%ebp)` 读取字符串地址作为参数，调用 `puts`，最后执行 `leave` 和 `ret`。因此新函数需要提供字符串地址，还要让这段收尾逻辑能正常返回。

## 先留空，再确定两个相对距离

1. 函数序言保存原帧指针并建立当前栈帧。紧接着的 `call` 将下一条指令的地址压栈，`popl %eax` 将它读入 `%eax`。这个基准位于 `start + 8`。脚本先为加法指令的四字节常量留空。
2. 把原帧指针和返回地址分别读到 `%edx`、`%ecx`，预留 16 字节，把这两个值依次复制到新区域开头。让 `%ebp` 指向该区域，再用 `movl %eax, 0x0c(%ebp)` 将 `%eax` 中算出的字符串地址写入新帧中偏移 12 字节的位置，供已有输出逻辑读取。
3. 令 `jump_offset = start + len(code)`。写入五字节跳转指令，相对距离为 `0x7e - (jump_offset + 5)`。减去的是跳转指令结束位置。
4. 此时 `string_offset = start + len(code)`，追加学号的 ASCII 字节和结尾零。在 `code` 下标 10 处回填 `string_offset - (start + 8)`，运行时这项与 `%eax` 中的基准相加，恰好指向字符串。

## 写回节内副本

脚本检查 `start + len(code)` 不超过 `size`，把指令和字符串写入 `text`。若末端还没到 `0xd5`，用 NOP 补到该边界之前。最后用 `text` 替换原切片并写到 `destination`。原有 `puts` 重定位仍由链接器处理。
