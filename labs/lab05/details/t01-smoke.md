# 被覆盖的 `%ebp` 为什么不用恢复？

以下命令在 `labs/lab05` 目录运行。

## 先把 107 个填充字节按偏移摆开

[smoke 的输入](../t01-smoke/README.md) 是 107 个 `0x41` 后接 `smoke` 的地址。按从缓冲区起点算的偏移，最后四个 `A` 落在 103–106；这四字节正是 `getbuf` 保存的旧 `%ebp`。紧接的偏移 107–110 是返回地址 `d5 93 04 08`。

`getbuf` 用 `leave` 和 `ret` 收尾：

```asm
 8049c58: leave
 8049c59: ret
```

`leave` 等价于 `mov %ebp,%esp; pop %ebp`。它先把栈顶退到当前 `$ebp`，从那里弹出四个 `A` 写进 `%ebp`，于是 `%ebp` 成为 `0x41414141`；此时 `%esp` 指向原 `%ebp+4`，随后 `ret` 才从那里取出 `0x080493d5`。

## 再看 `smoke` 开头有没有用这个旧值

```asm
080493d5 <smoke>:
 80493d5: push   %ebp
 80493d6: mov    %esp,%ebp
 ...
 80493fd: call   8049130 <exit@plt>
```

`smoke` 的第一条 `push %ebp` 只是把已经损坏的值存到栈上，第二条 `mov %esp,%ebp` 立刻按当前栈顶建立自己的新帧。它不读取 `0x8(%ebp)` 之后的栈参数。函数末尾调用 `exit(0)`，从不执行 `leave; ret` 返回调用者，所以损坏的旧 `%ebp` 没有被用来找局部变量或返回地址。

这解释了为什么 smoke 可以只覆盖返回地址而不恢复调用者的帧。若要让 `getbuf` 返回 `test` 继续执行，就必须把偏移 103 的旧 `%ebp` 写回原值，[boom](../t05-boom/README.md) 做的正是这件事。

[源码](../t01-smoke/) · [实验目录](../README.md)
