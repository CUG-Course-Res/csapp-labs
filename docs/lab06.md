# lab06 实现说明

## 题目对应

本实验要求修改可重定位目标文件中的静态数据 , 指令和重定位记录 , 再使用链接器观察 ELF 结构和结果 . 实现文件是 [../labs/lab06/tools/patch_object.py](../labs/lab06/tools/patch_object.py) 和 [../labs/lab06/tools/phase3_patch.c](../labs/lab06/tools/phase3_patch.c) , 原始输入位于 [../labs/lab06/materials/](../labs/lab06/materials/) .

## 阶段实现

| 阶段 | 修改内容 | 运行结果 |
| --- | --- | --- |
| `phase1` | 只替换 `.data+0x9a` 的字符串区域 | `20241003223` |
| `phase2` | 只替换 `.text` 中的入口逻辑和嵌入字符串 | `20241003223` |
| `phase3` | 保留 `phase3.o` 不变 , 通过补丁对象提供映射数组符号 | `191220086` |
| `phase4` | 只改写 `.rodata` 中与 cookie 字符对应的 switch 表项 | `191220086` |
| `phase5` | 恢复 `.rel.text` 中 7 条被清零的 `REL` 记录 | `UuUHH[[!?` |
| `phase6` | 恢复 8 条 PIC 记录并补回两个 thunk 函数 | `a*aTTgg-K` |

`phase1` 和 `phase2` 使用学号参数 . `phase3` 至 `phase6` 使用随附目标文件中的固定数据 , 因此其输出由材料版本决定 .

## 关键实现

- `patch_object.py` 解析 ELF32 头 , 节头表 , 符号表和 `SHT_REL` 重定位节 .
- `phase1` 只写 `.data` 的指定字符串区域 , 不改动其他节 .
- `phase2` 在 `.text` 的预留区域中写入新的函数体和学号字符串 .
- `phase3_patch.c` 定义 `NQqPQyqUth` 数组 , 让链接器按照符号解析规则解析 `phase3.o` 的引用 .
- `phase4` 根据 cookie `SNXGJTCFP` 和目标输出 `191220086` 改写 `.rodata` 跳转表 , 不改 `.text` 和重定位节 .
- `phase5` 按重定位位置恢复 7 条 `R_386_32` 或 `R_386_PC32` 记录 .
- `phase6` 按 PIC 指令形式恢复 `R_386_GOTPC` 和 `R_386_GOT32X` 记录 , 并把两个四字节 thunk 从 NOP 序列恢复为 `mov eax,[esp]; ret` 和 `mov ebx,[esp]; ret` .

所有输出文件都写入 `build/` . `materials/*.o` 不会被原地修改 , 并且必须保留在版本控制中 .

## 运行

```sh
make STUDENT_ID=20241003223
make inspect
make check
objdump -dr -Mintel build/phase6.patch.o
```

## 材料版本冲突

实验 PDF 把 phase5/6 的目标字符串写成 `?K?b[Sl?Q@` , 共 10 个字符 . 但当前随附的 `phase5.o` 和 `phase6.o` 在 `.data+0x100` 或 `.data+0xa0` 中嵌入的是 9 个字符的 `191220086` . 这两个函数都使用 `strlen` , 所以它们只能处理材料中的 9 个字符 , 不能在不改变题目禁止修改的数据节的情况下产生 10 个字符的输出 .

因此 , 当前实现已经完成 phase5/6 的代码要求 : 7 条和 8 条被清零的重定位记录均已恢复 , PIC thunk 也已恢复 , 链接后的程序不再崩溃 . `make check` 采用随附对象的实际输出 `UuUHH[[!?` 和 `a*aTTgg-K` . 如果课程服务器提供的是另一版对象文件 , 应重新根据该版本的 `readelf -r` , `objdump -dr` 和内嵌字符串更新验证目标 , 不应为了匹配 PDF 直接篡改当前材料的非重定位内容 .
