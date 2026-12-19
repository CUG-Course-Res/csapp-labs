# 实验六 程序的链接

本实验通过修改和链接可重定位目标文件 , 观察符号解析 , 重定位和 ELF 文件结构 .

## 实验内容

1. 分析静态数据对象对应的 ELF 数据节并完成 `phase1` .
2. 分析指令对应的 ELF 代码节并完成 `phase2` .
3. 通过符号解析完成 `phase3` .
4. 通过 switch 跳转表和重定位完成 `phase4` .
5. 恢复被清零的重定位记录并完成 `phase5` .
6. 恢复 PIC 重定位记录和 thunk 函数并完成 `phase6` .
7. 使用 `readelf` , `objdump` 和链接器验证修改结果 .

## 实现文件

- [./Makefile](./Makefile) : 生成六个修改后的目标文件并链接六个可执行文件 .
- [./tools/patch_object.py](./tools/patch_object.py) : 解析 ELF32 节表 , 修改指定节并恢复重定位记录 .
- [./tools/phase3_patch.c](./tools/phase3_patch.c) : 为 `phase3.o` 提供符号解析所需的映射数组 .
- [./materials/](./materials/) : 原始 `main.o` , 各阶段 `phaseN.o` 和实验说明 .

## 运行

先传入自己的学号生成实验六的工作副本 :

```sh
make STUDENT_ID=<your-student-id>
make inspect
make check
```

输出文件位于 [./build/](./build/) , 原始材料不会被原地修改 . `phase1` 只改变 `.data` 节中指定的字符串区域 , `phase2` 只改变 `.text` 节中的函数体和嵌入字符串 , `phase3` 生成独立的补丁对象 , `phase4` 只改写 `.rodata` 跳转表 , `phase5` 只恢复 `.rel.text` 中的 7 条记录 , `phase6` 只恢复 8 条 PIC 记录并补回两个 thunk 函数 . `materials/*.o` 是实验的必要输入 , 必须保留并纳入版本控制 .

需要注意 , 当前随附的 `phase5.o` 和 `phase6.o` 内嵌字符串是 9 个字符的 `191220086` , 而实验 PDF 写出的 phase5/6 目标字符串 `?K?b[Sl?Q@` 是 10 个字符 . `strlen` 因此只能处理材料中的 9 个字符 . 本仓库保留题目限制下的正确修复结果 , `make check` 验证随附材料实际输出为 `UuUHH[[!?` 和 `a*aTTgg-K` , 不篡改被要求保持不变的 `.data` 或 `.rodata` 内容来强行匹配 PDF 目标 .

## 阅读入口

- [../../docs/lab06.md](../../docs/lab06.md) : 说明 ELF 解析 , 节内修改和重定位调用 .
- [./实验六.pdf](./实验六.pdf) : 本班实验范围和原始要求 .
