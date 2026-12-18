# lab03 实现说明

## 题目对应

本实验要求比较按值传递和按地址传递 , 画出过程调用栈帧 , 并观察 `strcpy` 缺少边界检查导致的越界问题 . 实现文件是 [../labs/lab03/src/calls.c](../labs/lab03/src/calls.c) , [../labs/lab03/src/bug.c](../labs/lab03/src/bug.c) 和 [../labs/lab03/src/hack.c](../labs/lab03/src/hack.c) .

## 输入 -> 处理 -> 输出

- 两个整数值 -> `swap_by_value` 只交换形参副本 -> 调用者的 `a` 和 `b` 不变 .
- 两个整数地址 -> `swap_by_address` 通过指针写回原对象 -> 调用者的 `a` 和 `b` 互换 .
- 一段超过 16 字节的字符串 -> `strcpy` 写入 `buffer[16]` -> 可能覆盖保存的帧信息和返回地址 .
- 一个目标地址 -> `hack` 按当前 32 位栈布局构造 28 字节填充和地址 -> 启动 `bug` 观察控制流变化 .

Makefile 使用 `-O0` , `-g` 和 `-fno-omit-frame-pointer` 方便 GDB 观察 . `bug` 额外关闭栈保护和 PIE , 只是为了保留课程实验中的可观察条件 . 这不是安全代码的推荐写法 .

## 运行

```sh
make
./build/calls
./build/bug hello
```

实际地址覆盖需要 32 位 Linux 的目标布局和 GDB 检查 , 不能只根据当前 Mac 上的地址推断最终结果 .

在当前 Makefile 的 32 位构建条件下 , GDB 显示 `buffer` 位于 `$ebp-0x18` , 保存的返回地址位于 `$ebp+4` , 因此二者之间的偏移为 28 字节 . `hack` 只在 32 位构建下工作 , 并且应从 `labs/lab03` 目录运行 :

```sh
make CC=gcc CFLAGS="-m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic"
hacker=$(nm -n build/bug | awk '$3 == "hacker" {print "0x" $1; exit}')
./build/hack "$hacker"
```

实际使用时应通过 `nm -n build/bug` 或 GDB 重新确认 `hacker` 的地址 .
