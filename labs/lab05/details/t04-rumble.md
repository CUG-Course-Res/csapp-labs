# 为什么 rumble 的字符串必须写成 `6A64D17E`？

以下命令在 `labs/lab05` 目录运行。

## 先看 `eval2equal` 收到的两个实参

在 `rumble` 里，`call eval2equal` 前压入的是 cookie 和 `0x8(%ebp)` 指向的字符串：

```asm
 804951a: mov    0x804d1a0,%eax
 8049522: push   %eax
 8049523: push   0x8(%ebp)
 8049526: call   80494ae <eval2equal>
```

`eval2equal(char *strval, unsigned val)` 的名字里，第一个实参是指向字符的指针，第二个才是整数。进入函数后，`0x8(%ebp)` 是 `strval` 的地址，`0xc(%ebp)` 是 cookie 的副本。把字符串地址当作整数，或者用整数的十进制文本去比，都不会通过。

在 GDB 里停在 `0x8049526`，执行 `x/s *(char**)$esp` 会看到 `6A64D17E`——这次 `$esp` 顶部是刚压入的第一个实参，也就是字符串地址。再执行 `x/16bx` 可以看第 9 个字节是 `0x00`。

## 读 `eval2equal` 用的格式串

用 GDB 读取 `sprintf` 的格式参数：

```gdb
x/s 0x804b0e3
```

```text
0x804b0e3:	"%.8X"
```

`%.8X` 把整数格式化成 8 位大写十六进制、不足前面补零、没有 `0x`。`sprintf` 后紧接着的 `memcmp` 压入长度参数 `$0x9`：

```asm
 80494e7: push   $0x804b0e3
 ...
 80494ef: call   sprintf@plt
 ...
 80494fa: push   $0x9
 80494fc: push   -0xc(%ebp)
 80494ff: push   0x8(%ebp)
 8049502: call   memcmp@plt
```

所以比较的是 8 个字符和最后一个零字节。`0x6a64d17e` 对应 `6A64D17E`，后面还要跟 `\0`。把字母写成小写，或者让第 9 个字节不是零，`memcmp` 的返回值都不为 0。

## 用 C 字符串的眼光看输入

在 GDB 里对 `0x556833b1` 执行 `x/s`，看到的是从首字符开始的 `6A64D17E`；`x/16bx` 则在第 9 个字节显示 `0x00`。`strval` 只是地址，`*strval` 只是首字符 `'6'`；`printf("%s", 0x8(%ebp))` 和 `memcmp` 都从那里逐字节读到第一个零。字符串长度是到第一个零为止的字节数，这里是 8；加上终止零占 9 字节；而缓冲区本身的容量是 103 字节。

[`rumble` 的输入](../t04-rumble/README.md) 之所以把字符串放在偏移 88，而不是随便放进缓冲区：`printf` 的调用也会用栈，若字符串处在它使用的范围里，会被覆盖成乱码。比较通过只能说明 `eval2equal` 执行得早；要看到正确的 `Rumble!` 消息，字符串内容得一直保留到 `printf` 读完。

[源码](../t04-rumble/) · [实验目录](../README.md)
