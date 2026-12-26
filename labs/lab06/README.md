# 实验六　程序的链接

先看[课程原题](实验六.pdf)的“完成作业”：它只列出 2.1 phase1 和 2.2 phase2，这两题是必做。[链接与 ELF 题目](materials/题目_链接与ELF.pdf)另外描述了 phase3 到 phase6，本目录把它们作为附件扩展练习保留。进入 `labs/lab06` 后，从第一题的 `make -B build/t01-data` 开始。

1. [Phase 1（2.1 必做）　只改数据，怎样改掉输出？](t01-data/README.md)
2. [Phase 2（2.2 必做）　只改代码节，字符串地址从哪里来？](t02-text/README.md)
3. [Phase 3（附件扩展）　新增一个数组，原函数为什么会用它？](t03-symbol/README.md)
4. [Phase 4（附件扩展）　怎样从分支里的常量找到跳转表应填的值？](t04-switch/README.md)
5. [Phase 5（附件扩展）　为什么 call 在 0x10f，重定位却填 0x110？](t05-relocation/README.md)
6. [Phase 6（附件扩展）　为什么恢复重定位后还要检查取址函数？](t06-pic/README.md)

在 `labs/lab06` 运行 `make check` 会依次检查六个阶段，本轮退出 0。要单独看一题，按各题 README 里的命令操作。

做到 phase3 时会看到 `191220086` 而不是 `20241003223`。这是本套附件沿用的往届示例学号。按已确认的验收口径，phase1、phase2 写入当前学号 `20241003223`；phase3、phase4 输出示例学号 `191220086`；phase5、phase6 依次输出 `UuUHH[[!?` 和 `a*aTTgg-K`。题面 PDF 的 `?K?b[Sl?Q@` 属于另一套示例数据，不用于比对本套附件。两串学号都合法，不要求统一；原因和逐项数据见[附件版本与示例学号口径](details/materials.md)。
