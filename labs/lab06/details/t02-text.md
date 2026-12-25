# 只改代码节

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

[源码](../t02-text/) · [实验目录](../README.md)
