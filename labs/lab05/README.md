# 实验五　把 `getbuf` 的返回地址改成什么？

[实验五](实验五.pdf)的作业列了 2.1 smoke、2.2 fizz；[配套题目](materials/题目_缓冲区溢出攻击.pdf)把它们叫作 Level 0、1，并继续给出 Level 2–5。先做前两关，后面四关都在同一套 `getbuf`/`bufbomb` 上，把返回地址、参数、机器码和栈状态逐项安排好。命令默认在 `labs/lab05` 目录运行，userid 用仓库默认的 `20241003223`，它对应的 cookie 是 `0x6a64d17e`。

## 先做哪两关？

1. [2.1 smoke（必做）：程序没有崩溃能证明内存安全吗？](t01-smoke/README.md)
2. [2.2 fizz（必做）：参数类型正确就代表值有效吗？](t02-fizz/README.md)

## 接下来怎样沿返回地址做扩展？

3. [bang（扩展）：全局状态为什么影响下一次调用？](t03-bang/README.md)
4. [rumble（扩展）：字符串长度和容量为什么不同？](t04-rumble/README.md)
5. [boom（扩展）：返回值正确就能证明函数正确吗？](t05-boom/README.md)
6. [kaboom（扩展）：一次成功能说明每次都可靠吗？](t06-kaboom/README.md)

## 作业范围到哪一级？

[实验五](实验五.pdf)只列 smoke、fizz；[配套题目](materials/题目_缓冲区溢出攻击.pdf)写“本学期只要求完成本实验的前 4 级别（即 Level 0-3）”。本目录按课程页的作业清单把 smoke、fizz 列为必做，bang–kaboom 列为扩展；附件文档里那句范围说明按旧版材料看待。
