# `bang` 为什么改 `global_value` 才通过？

以下命令在 `labs/lab05` 目录运行。

## 先找 `bang` 读取的是哪个地址

把 `bang` 的比较部分读出来：

```sh
objdump -M att --no-show-raw-insn --disassemble=bang materials/bufbomb
```

```asm
 8049459: mov    0x804d1a8,%eax
 804945e: mov    %eax,%edx
 8049460: mov    0x804d1a0,%eax
 8049465: cmp    %eax,%edx
 8049467: jne    804948e <bang+0x3b>
```

这里两条 `mov` 读的是一次调用中的固定地址：`0x804d1a8` 是 `global_value`，`0x804d1a0` 是 cookie。整段 `bang` 里没有访问 `0x8(%ebp)` 的指令，所以 `bang(int val)` 的形参 `val` 与比较结果无关。把 `val` 设成 cookie 不会改变 `global_value`，比较仍会走 `Misfire`。

## 用 GDB 看它从 0 变成 cookie

[`bang` 的输入](../t03-bang/README.md) 里那段机器码先执行：

```text
movl $0x6a64d17e,0x804d1a8
```

在 `Gets` 返回后读 `x/wx 0x804d1a8`，看到 `0x00000000`；继续执行到 `bang` 入口再读，变成 `0x6a64d17e`，与 `x/wx 0x804d1a0` 的 cookie 相同。这一步解释的是“谁给 `global_value` 赋值”：不是调用者的 `val`，而是输入里那段 `movl`。

`global_value` 不随函数调用结束而消失，所以同一进程的后一轮会读到上一次写的值；重新运行 `bufbomb` 时它是新进程，又从初始值 0 开始。本题的验证只运行一次 `bang`，`validate(2)` 看到相等后打印 `VALID`，再由 `exit(0)` 结束。

[源码](../t03-bang/) · [实验目录](../README.md)
