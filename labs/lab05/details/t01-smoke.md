# 控制流

## 正常调用返回到哪里

按[题目中的 C 伪代码](../materials/题目_缓冲区溢出攻击.pdf)，`test()` 先声明整数 `val`，再用 `uniqueval()` 的返回值初始化局部变量 `local`。执行 `val = getbuf()` 时，调用者暂停，等待 `getbuf` 返回，再把结果赋给 `val`。

正常路径下一步是检查 `local` 是否仍等于 `uniqueval()`。返回值和返回位置是两个不同概念：前者决定 `val` 得到什么，后者决定处理器接下来执行哪段代码。

## 识别 smoke 路径

`smoke()` 不接收参数。题目中它先打印 `Smoke!: You called smoke()`，再调用 `validate(0)`，最后执行 `exit(0)` 结束进程。因此它没有把一个整数返回给 `test` 供后续比较。

`make_payload.py` 的 `parser` 只接收输出路径，默认是 `build/t01-smoke.hex`。脚本末尾的 `write_hex(args.output, payload)` 负责写文件，不会执行上述 C 函数。文件存在与观察到 `smoke` 的运行路径是两件事。

[源码](../t01-smoke/) · [实验目录](../README.md)
