# PIC 的重定位和两个 thunk 各在做什么？

在 `labs/lab06` 先看修好后的引用：

```sh
readelf -r build/t06-pic.o | grep -E 'GOT(PC|32X)'
```

其中会有 `R_386_GOTPC` 和 `R_386_GOT32X`。前者要求链接器填入“当前指令位置到 GOT 基址的距离”，后者要求填入“GOT 中某个表项相对当前指令位置的距离”。两者都以运行时的当前位置为基准，所以先要有一段机器码把当前位置取出来。

## 先补八条符号引用

`restore_pic(source, destination)` 先复制文件到 `data`，创建 `elf = Elf32(data)`，再沿用[上一题的记录写法](t05-relocation.md)对 `.rel.text` 操作。`info == 0` 的记录正好八条，按下面顺序填入：

```python
(0x0C, "_GLOBAL_OFFSET_TABLE_", R_386_GOTPC),
(0x61, "_GLOBAL_OFFSET_TABLE_", R_386_GOTPC),
(0x92, "yAnKQn", R_386_GOT32X),
...
```

全部八项见[phase 6 的 README](../t06-pic/README.md)。`R_386_GOTPC` 的类型号是 10，`R_386_GOT32X` 是 43；记录里第二个 32 位字段仍然是 `(符号索引 << 8) | 类型`。例如 `0x92` 的项目写入 `0x92` 和 `(yAnKQn 的索引 << 8) | 43`，链接器就会把 `yAnKQn` 在 GOT 表项里的地址按相对位置填回该字段。

## 谁去写算 GOT 地址需要的寄存器？

用 `objdump -M att -d -j .text.__x86.get_pc_thunk.ax materials/phase6.o build/t06-pic.o` 看两版函数体：原版四字节都是 `90`（NOP），改后是 `8b 04 24 c3`，即：

```asm
mov    (%esp),%eax
ret
```

调用这个函数时，`call` 已经把返回地址（也就是调用后的那条指令地址）压栈。`mov (%esp),%eax` 把这个地址存进 `%eax`，`ret` 返回；前面的 `R_386_GOTPC` 正好用 `%eax` 加上一个相对距离得到 GOT 基址。`.text.__x86.get_pc_thunk.bx` 的恢复字节是 `8b 1c 24 c3`，把栈顶地址读到 `%ebx`。它的调用方也要用 `%ebx` 基准，所以两处都不能漏。

脚本随后用 `elf.section(section_name)` 取得两节的 `offset` 和 `size`；长度必须正好是四字节，否则报错，确认后再用 `data[offset:offset + size] = replacement` 覆盖。八条重定位先恢复、两个 thunk 后恢复，最后一次性写出 `destination`。原来的 NOP 函数不会更新寄存器；缺了这一步，GOT 的相对距离即使填对也得不到可用的基址。

[回到 Phase 6](../t06-pic/README.md) · [附件版本说明](materials.md) · [源码](../t06-pic/) · [实验目录](../README.md)
