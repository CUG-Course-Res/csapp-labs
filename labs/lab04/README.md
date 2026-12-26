# 实验四　二进制程序逆向工程：七个阶段各在检查什么？

先看[实验四.pdf](实验四.pdf)的作业清单：2.1 phase0、2.2 phase1 是必做，2.3 phase2 标为选做。配套的[题目说明](materials/题目_二进制逆向工程.pdf)里有“本学期只要求完成前 4 阶段”的旧版说明，本目录按课程页的作业清单标注，phase3–6 仍作为扩展保留。

每一关都可以从 `materials/bomb` 的对应函数开始：用 `objdump` 找到比较发生在哪条指令、拿什么地址和输入比，再用 GDB 停在调用前后看寄存器和内存。下面七篇就是这条路线。

## 按什么顺序做

必做先看：

1. [2.1 字符串 phase0（必做）：一行文本要和什么比较？](t01-phase0-string/README.md)
2. [2.2 浮点数表示 phase1（必做）：两个整数怎样表示一个 double？](t02-phase1-float/README.md)

选做和扩展接着看：

3. [2.3 循环 phase2（选做）：九个整数要满足什么关系？](t03-phase2-loop/README.md)
4. [phase3（扩展）：分支编号等于分支结果吗？](t04-phase3-switch/README.md)
5. [phase4（扩展）：递归调用返回的值代表什么？](t05-phase4-arithmetic/README.md)
6. [phase5（扩展）：查表时下标和值有什么区别？](t06-phase5-chain/README.md)
7. [phase6（扩展）：链表中的顺序由什么决定？](t07-phase6-arguments/README.md)

每篇末尾的“补充说明”另给一个更小的演算，用来核对同一关里的关键数字。
