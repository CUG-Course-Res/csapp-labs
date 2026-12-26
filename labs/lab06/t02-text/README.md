# Phase 2（2.2 必做）　只改代码节，字符串地址从哪里来？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

在 `labs/lab06` 目录构建并运行：

```sh
make -B build/t02-text
./build/t02-text
```

```text
20241003223
```

题目 2.2 只允许改 `materials/phase2.o` 的 `.text` 节；[Makefile](../Makefile) 用 [patch.py](patch.py) 生成 `build/t02-text.o`，再把它与 `materials/main.o` 链接成 `build/t02-text`。程序仍然只打印学号，但这次的字符串必须放在代码节里，还要让原来的输出调用找到它。

## 先确认改动只发生在 `.text`

```sh
readelf -SW materials/phase2.o | grep ' .text '
wc -c materials/phase2.o build/t02-text.o
cmp -l materials/phase2.o build/t02-text.o | sed -n '1p;$p'
cmp -l materials/phase2.o build/t02-text.o | wc -l
```

节头给出的 `.text` 文件范围是 52 到 266（文件偏移 `0x34`，大小 `0xd7`），两个文件都是 1508 字节。`cmp -l` 的首末记录是：

```text
 201 220 350
 249 220   0
```

第一列从 1 开始数，换成 0 开始的偏移是 200 到 248；记录总数是 49。这个范围完全落在 `.text` 内，其他节没有改动。

## 原输出路径需要哪一个参数

运行 `objdump -M att -dr build/t02-text.o`，先看原函数里已有的一段输出逻辑：

```asm
 7e: 83 ec 0c          sub    $0xc,%esp
 81: ff 75 0c          push   0xc(%ebp)
 84: e8 fc ff ff ff    call   puts
 ...
```

`0x7e` 处的 `push 0xc(%ebp)` 把当前帧指针上方 12 字节处的值压栈，紧接着调用 `puts`，所以 `0xc(%ebp)` 就是要提供的字符串地址。原函数在本节中的这一条输出路径从 `0x7e` 开始；要让它输出学号，新建的函数只要在进入它之前把字符串地址写进 `0xc(%ebp)`，然后跳到 `0x7e` 即可。

补丁后的 `do_phase` 从节内偏移 `0x91` 开始。下面只留与取地址有关的几条：

```asm
 94: e8 00 00 00 00    call   99 <do_phase+0x8>
 99: 58                pop    %eax
 9a: 05 20 00 00 00    add    $0x20,%eax
 ...
 b1: 89 45 0c          mov    %eax,0xc(%ebp)
 b4: e9 c5 ff ff ff    jmp    7e <kfSvKnbh+0x1d>
```

`call` 把下一条指令的地址 `0x99` 压栈，`pop %eax` 取出它，再 `add $0x20`：`0x99 + 0x20 = 0xb9`。从 `0xb9` 起就是追加的学号字节（`32 30 ... 33 00`）。`0xb1` 把该地址写入 `0xc(%ebp)`，`0xb4` 再跳回原有输出路径的 `0x7e`。`0xb1` 的写入位于 `0x81` 的读取之前吗？按地址看它在后面，但 `0xb4` 的跳转先把控制流送回了 `0x7e`，之后才执行 `0x81` 的 `push 0xc(%ebp)`。

## 新函数体和两个相对距离怎样拼出来

[patch.py](patch.py) 把 `start` 设为 `0x91`，在那里按执行顺序重建一个函数。开头 `push %ebp; mov %esp,%ebp` 建立新帧，随后用 `call` 加 `pop %eax` 取得一个以 `0x99` 为基准的运行地址。旧帧指针和返回地址先被读到 `%edx`、`%ecx`，复制到新预留的 16 字节区域；随后把 `%ebp` 指向这块区域，再用 `mov %eax,0xc(%ebp)` 写入算好的字符串地址。

两个距离要算准。首先，新的函数体到 `jump_offset = start + len(code)` 时，脚本写一条五字节跳转，目标距离是

```text
0x7e - (jump_offset + 5)
```

减去的 5 是 `e9` 加四字节位移的总长度。紧接着 `string_offset = start + len(code)` 就是学号字节的位置。`%eax` 里保存的是 `start + 8`（即 `0x99`），所以 `add` 指令的立即数要填 `string_offset - (start + 8)`，脚本用 `struct.pack_into("<i", code, 10, ...)` 回填这个位置。最后，`start` 到 `0xd5` 之间多出来的空间用 `0x90` 补齐，保持 `.text` 原来的长度。

[下一步：Phase 3](../t03-symbol/README.md) · [更细的代码构造过程](../details/t02-text.md) · [实验目录](../README.md)
