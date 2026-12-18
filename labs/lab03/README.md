# 实验三 程序的机器级表示

本实验把 C 语言语句 , 函数调用 , 栈帧和机器级指令联系起来 , 并观察缓冲区越界对程序控制流的影响 .

## 实验内容

1. 对比按值传递和按地址传递参数的过程调用 .
2. 使用反汇编和 GDB 分析参数 , 返回地址和局部变量在栈帧中的位置 .
3. 分析无边界检查的字符串复制导致的缓冲区越界问题 .
4. 在受控实验程序中观察输入数据改变返回控制流的过程 .

## 实现文件

- [./Makefile](./Makefile) : 使用便于观察栈帧的编译选项构建三个程序 .
- [./src/calls.c](./src/calls.c) : 对比按值传递和按地址传递 .
- [./src/bug.c](./src/bug.c) : 使用 `strcpy` 构造受控的缓冲区越界示例 .
- [./src/hack.c](./src/hack.c) : 生成输入并启动 `bug` .

## 运行

```sh
make
./build/calls
./build/bug hello
```

`bug` 使用了关闭栈保护和关闭 PIE 的编译选项 , 目的是保留课程中观察栈帧和返回地址的实验条件 . 实际的返回地址覆盖实验应在 32 位 Linux 环境中结合 GDB 完成 , 不应把 macOS 上的普通编译结果当作最终攻击结果 .

`hack` 按当前 32 位栈布局使用 28 字节填充覆盖 `bug` 的返回地址 . 它必须从本目录运行 , 并且目标地址应通过 `nm -n build/bug` 或 GDB 重新确认 :

```sh
make CC=gcc CFLAGS="-m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic"
hacker=$(nm -n build/bug | awk '$3 == "hacker" {print "0x" $1; exit}')
./build/hack "$hacker"
```

## 阅读入口

- [../../docs/lab03.md](../../docs/lab03.md) : 从函数调用和栈帧进入代码 .
- [./实验三.pdf](./实验三.pdf) : 原始实验要求 .
