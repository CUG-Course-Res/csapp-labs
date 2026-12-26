# `uniqueval` 两次为什么相等，下一次运行为什么又会变？

以下命令在 `labs/lab05` 目录运行。

## 先读它调用了哪些库函数

```sh
objdump -M att --no-show-raw-insn --disassemble=uniqueval materials/bufbomb
```

```asm
080499c8 <uniqueval>:
 ...
 80499ce: call   8049100 <getpid@plt>
 ...
 80499d6: push   %eax
 80499d7: call   8049050 <srandom@plt>
 ...
 80499df: call   8049230 <random@plt>
 80499e4: leave
 80499e5: ret
```

`uniqueval` 先取当前进程号，把它传给 `srandom()`，再返回 `random()` 的第一个值。调用它的两次都在同一进程里，`getpid()` 相同，`srandom(pid)` 每次都把随机数序列重新设到同一个起点，所以两次返回值相等。

换一次运行就是另一个进程，进程号改变，返回值也不同。这就解释了为什么 [boom 的 GDB 记录](../t05-boom/README.md) 里这个数是 `0x2b6484`，再运行一次会看到别的值；固定的不是这个数本身，而是“同一进程内两次一样”。

## 这个值能当作栈保护吗

回到 `test` 的两处 `call uniqueval`：第一次的返回值存到 `-0x10(%ebp)`，`getbuf` 返回后再调用一次，只比较这两次的结果。它检查的是自己的局部对象有没有被改；这不是编译器自动插入的栈金丝雀。栈金丝雀是编译器在函数入口放进栈帧、在 `ret` 前核对的值；`uniqueval` 的比较发生在 `getbuf` 返回之后，若返回地址已被改写，控制流可能根本到不了这里。所以能骗过 `uniqueval` 的输入不等于被栈保护拦住了。

[源码](../t05-boom/) · [实验目录](../README.md)
