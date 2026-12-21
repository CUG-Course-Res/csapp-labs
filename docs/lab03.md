# lab03 实现说明

lab03 从 C 语言函数调用进入机器级栈帧和控制流 .
每一题都对应 `labs/lab03/` 下的一个 `tNN-` 目录 .

## t01-calls

### 做法

`t01-calls/main.c` 把两个交换函数分开 :

- `swap_by_value` 接收整数副本 , 只改变被调用函数自己的形参 .
- `swap_by_address` 接收整数地址 , 通过指针写回调用者的局部变量 .

### 检查

```sh
cd labs/lab03
make build/t01-calls
./build/t01-calls
objdump -d -Mintel build/t01-calls
```

程序返回值为 `0` 时 , 说明按地址调用后的 `a` 和 `b` 已经互换 .

## t02-stack-and-control-flow

### 做法

`t02-stack-and-control-flow/bug.c` 提供一个固定大小的 `buffer[16]` , 并保留课程题目要求的 `strcpy` 调用 .
`t02-stack-and-control-flow/hack.c` 是一个单独的输入构造器 , 不修改 `bug.c` .
它把 28 字节填充和 `hacker` 的 32 位小端地址交给 `bug` .

### 第一步 : 观察普通调用

```sh
make build/t02-stack-and-control-flow/bug
./build/t02-stack-and-control-flow/bug hello
```

### 第二步 : 确认栈帧

```sh
gdb -q build/t02-stack-and-control-flow/bug
```

在 GDB 中执行 :

```text
break outputs
run hello
info registers ebp esp
disassemble outputs
x/32wx $ebp-0x20
```

当前 32 位构建通常把 `buffer` 放在 `$ebp-0x18` 附近 , 把保存的返回地址放在 `$ebp+4` .
这个偏移必须根据当前构建重新确认 .

### 第三步 : 观察受控返回

```sh
make build/t02-stack-and-control-flow/hack
hacker=$(nm -n build/t02-stack-and-control-flow/bug | awk '$3 == "hacker" {print "0x" $1; exit}')
./build/t02-stack-and-control-flow/hack "$hacker"
```

输出 `being hacked` 表明 `ret` 已经从覆盖后的返回地址进入 `hacker` .

## 环境边界

lab03 的地址和栈布局依赖 32 位 Linux 构建 .
macOS 可以阅读源码 , 但不应把 macOS 的地址当作最终实验结论 .
最终验证使用 SSH 231 :

```sh
make clean
make CC=gcc CFLAGS="-m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic"
make check
```
