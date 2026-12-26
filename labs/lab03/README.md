# 实验三　程序的机器级表示

[实验三原题](实验三.pdf)中的两个程序都向内存写入数据。写入的目标是谁？写入的内容能否放得下？

[2.1 同样是 swap，为什么传整数没换，传地址却换了？](t01-calls/README.md) 两种调用分别改写了参数副本和原变量。[栈帧图](t01-calls/stack-frames.svg)标出它们的位置，[逐行推导](details/t01-calls.md)列出每次赋值后的内容。

[2.2 能正常回显，就说明复制安全吗？](t02-stack-and-control-flow/README.md) 判断[目标数组的容量是否足够](details/t02-stack-and-control-flow.md)时，除了字符串内容，还要算上结束标记。
