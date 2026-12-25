# 实验三 程序的机器级表示

本实验把 C 语言语句 , 函数调用 , 栈帧和机器级指令联系起来 .
每个题目放在自己的 `tNN-` 目录中 , 先完成单题 , 再运行整体检查 .

## 环境

从仓库根目录进入实验目录，后续命令均在此执行。整组构建可跳过，单题目标会自行建立输出目录。见 [Makefile](Makefile)。默认 GCC 使用 `-m32 -O0 -g -std=c11`。

```sh
cd labs/lab03
```

最终验收使用 SSH 231 上的 32 位 Linux 工具链 :

```sh
make clean
make
```

`-O0` , `-g` 和 `-fno-omit-frame-pointer` 便于 GDB 观察栈帧 .
`bug` 额外关闭栈保护和 PIE , 只用于保留课程实验的可观察条件 .

## t01-calls

### 题目

比较按值传递和按地址传递的区别 , 观察函数调用前后变量的变化 .

### 实现

源码位于 `t01-calls/main.c` .
`swap_by_value` 接收两个整数副本 , 所以函数内交换不会修改调用者的变量 .
`swap_by_address` 接收两个地址 , 通过指针写回调用者的局部变量 .

### 独立构建和运行

```sh
make build/t01-calls
./build/t01-calls
```

应看到按值调用后 `a` 和 `b` 不变 , 按地址调用后 `a` 和 `b` 互换 .
需要观察机器指令时执行 :

```sh
objdump -d -Mintel build/t01-calls
```

### 完成标准

程序返回值为 `0` , 并且输出中的最终值为 `a=22 b=15` .

## t02-stack-and-control-flow

### 题目

分析 `bug.c` 的栈帧 , 找出 `strcpy` 缺少边界检查造成的越界位置 , 再在课程提供的程序中观察返回控制流被改写的过程 .

### 实现

源码位于 `t02-stack-and-control-flow/bug.c` 和 `t02-stack-and-control-flow/hack.c` .
`bug.c` 提供受控的课程程序 , `hack.c` 只为这个程序构造输入 .

### 第一步 : 观察正常输入

```sh
make build/t02-stack-and-control-flow/bug
./build/t02-stack-and-control-flow/bug hello
```

`buffer` 只有 16 字节 .
`strcpy` 不检查输入长度 , 输入过长时会继续写到栈帧中的其他位置 .

### 第二步 : 用 GDB 确认栈布局

```sh
gdb -q build/t02-stack-and-control-flow/bug
```

进入 GDB 后执行 :

```text
break outputs
run hello
info registers ebp esp
disassemble outputs
x/32wx $ebp-0x20
next
```

在当前 32 位构建中 , `buffer` 通常从 `$ebp-0x18` 附近开始 , 保存的返回地址在 `$ebp+4` .
两者的偏移必须用当前构建的 GDB 或反汇编重新确认 , 不能直接套用其他机器的地址 .

### 第三步 : 运行受控跳转示例

```sh
make build/t02-stack-and-control-flow/hack
hacker=$(nm -n build/t02-stack-and-control-flow/bug | awk '$3 == "hacker" {print "0x" $1; exit}')
./build/t02-stack-and-control-flow/hack "$hacker"
```

应看到 :

```text
being hacked
```

`hack` 使用当前实验程序的 28 字节返回地址偏移 .
如果重新编译了 `bug` , 必须重新执行 `nm` 或使用 GDB 确认 `hacker` 地址 .

### 完成标准

能够说明以下关系 :

1. `buffer` 位于当前函数的栈帧中 .
2. 过长字符串会继续覆盖保存的帧信息和返回地址 .
3. `hack` 把 `hacker` 的地址放在返回地址位置后 , `ret` 会转到 `hacker` .
4. 程序在提供的 `bug` 上输出 `being hacked` .

## 整体检查

完成逐题阅读后 , 再使用下面的命令一次性回归 :

```sh
make check
```

`make check` 只是汇总检查 , 不替代上面的逐题步骤 .

## 阅读入口

- [../../docs/lab03.md](../../docs/lab03.md) : 更详细的逐题解释 .
- [./实验三.pdf](./实验三.pdf) : 原始实验要求 .
