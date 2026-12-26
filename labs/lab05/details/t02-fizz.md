# `fizz` 的 `val` 为什么在偏移 115？

以下命令在 `labs/lab05` 目录运行。

## 从 `getbuf` 的 `ret` 后数栈指针

[`fizz` 的输入](../t02-fizz/README.md) 把返回地址放在偏移 107–110，写的是 `fizz` 入口 `0x08049402`。`getbuf` 的 `leave` 把 `%esp` 设到旧 `%ebp` 并弹出旧 `%ebp`；接着 `ret` 从旧 `%ebp+4` 取出入口，并把 `%esp` 加到旧 `%ebp+8`。

现在读 `fizz` 的开头：

```asm
08049402 <fizz>:
 8049402: push   %ebp
 8049403: mov    %esp,%ebp
 ...
 8049408: mov    0x8(%ebp),%edx
 804940b: mov    0x804d1a0,%eax
 8049410: cmp    %eax,%edx
```

`push %ebp` 之后栈顶减四，`mov %esp,%ebp` 把这个位置设为新帧指针，所以新 `%ebp` 等于旧 `%ebp+4`。`0x8(%ebp)` 再往上八字节，就是旧 `%ebp+12`。从缓冲区首字节 `旧 %ebp-0x67` 算过来是 `0x67+12=0x73`，即十进制的 115。`fizz` 读的就是这个四字节。

## 用 GDB 的 `x/3wx` 对一下三个槽

在 `Gets` 返回后执行 `x/3wx $ebp+4`，这次看到：

```text
0x556833c4:	0x08049402	0x00000000	0x6a64d17e
```

这三个字从返回地址槽开始排。第一个是 `fizz` 入口，第二个是 `fizz` 的返回地址槽，第三个才是 `0x8(%ebp)` 读到的 `val`。中间为什么要留 `0x00000000`？因为 `ret` 跳到 `fizz` 之后，那个槽在 `fizz` 的新帧里正好是 `4(%ebp)`；两条分支都以 `exit(0)` 结束，从不 `ret`，所以这个占位值不会被用到。

[make_payload.py](../t02-fizz/make_payload.py) 的四段 `payload` 正是按这个顺序拼的：`A` 填充、`little_endian(FIZZ)`、`little_endian(0)`、`little_endian(args.cookie)`。少写中间那个零，cookie 就会落在 `fizz` 的返回地址位置，而 `0x8(%ebp)` 读到的仍是旧栈内容。

[源码](../t02-fizz/) · [实验目录](../README.md)
