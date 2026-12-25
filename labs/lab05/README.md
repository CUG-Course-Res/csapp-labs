# 实验五 缓冲区溢出攻击

比较六个关卡检查的程序状态，区分输入文件与实际运行结果。

[实验题目](实验五.pdf) · [构建规则](Makefile)

## Quick Start

在本实验目录查看已有的六份输入文件：

```sh
ls -lh build/t*.hex
```

## 题解概览

1. smoke：控制流。 [源码](t01-smoke/) · [推导](details/t01-smoke.md)

2. fizz：整数参数。 [源码](t02-fizz/) · [推导](details/t02-fizz.md)

3. bang：全局对象。 [源码](t03-bang/) · [推导](details/t03-bang.md)

4. rumble：字符串内容。 [源码](t04-rumble/) · [推导](details/t04-rumble.md)

5. boom：返回值和调用者状态。 [源码](t05-boom/) · [推导](details/t05-boom.md)

6. kaboom：Nitro 模式下同一进程的五次检查。 [源码](t06-kaboom/) · [推导](details/t06-kaboom.md)
