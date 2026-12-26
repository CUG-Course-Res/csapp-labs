# 2.1 同样是 swap，为什么传整数没换，传地址却换了？

[原题 2.1](../实验三.pdf) 给出两段独立程序，初值都是 `a=15, b=22`。第一段调用 `swap(&a, &b)`，第二段调用 `swap(a, b)`。两段都用临时变量 `t` 交换数据，为什么只有第一段能改变 `main` 里的两个整数？

仓库的 [main.c](main.c) 把两段合并，补全形参类型，把 `t` 命名为 `temporary`，并调换了调用顺序：先用 `swap_by_value` 对应题面第二段，再用 `swap_by_address` 对应第一段。以下输出和反汇编来自这个合并版本。在 [labs/lab03](../README.md) 目录执行：

```sh
make -B build/t01-calls
./build/t01-calls
```

```text
inside value call: x=22 y=15
after value call:   a=15 b=22
after address call: a=22 b=15
```

第一行是合并版本在 `swap_by_value` 内部增加的打印，后两行才是 `main` 读出的结果。函数里明明已经是 22、15，回到 `main` 却还是 15、22。要解释这个差别，得找到两次交换最后把数写进了哪里。

## 从 main 看两次调用传了什么

```sh
objdump -M att --no-show-raw-insn --disassemble=main build/t01-calls
```

先在输出中找带有两个函数名的 `call`，记下它们的位置：

```asm
124e:	call   119d <swap_by_value>
127b:	call   11e0 <swap_by_address>
```

要看懂调用前的指令，先得认出 `a` 和 `b`。往前找 [源码](main.c) 里 `int a = 15; int b = 22;` 对应的两个初值：

```asm
1235:	movl   $0xf,-0x14(%ebp)
123c:	movl   $0x16,-0x10(%ebp)
```

AT&T 语法先写源、后写目标。`$0xf` 是立即数 15，`movl` 把它写进 `%ebp` 以下 20 字节处的四字节空间，这个位置就是 `a` 的栈槽。同理，`$0x16` 是 22，`-0x10(%ebp)` 就是 `b`。先记住这两个位置是相对 **main 的帧指针** 而言的。

从 `124e` 往上看，`swap_by_value(a, b)` 的实参是这样准备的：

```asm
1243:	mov    -0x10(%ebp),%edx
1246:	mov    -0x14(%ebp),%eax
1249:	sub    $0x8,%esp
124c:	push   %edx
124d:	push   %eax
124e:	call   119d <swap_by_value>
```

前两条 `mov` 把 `b` 的值 22 读到 `%edx`，把 `a` 的值 15 读到 `%eax`。`sub` 调整栈顶以便对齐，不是第三个参数。两条 `push` 先压入 22，再压入 15。压进去的是从原变量读出的两个整数。

现在从 `127b` 往上看，`swap_by_address(&a, &b)` 用的还是那两个栈槽：

```asm
1273:	lea    -0x10(%ebp),%eax
1276:	push   %eax
1277:	lea    -0x14(%ebp),%eax
127a:	push   %eax
127b:	call   11e0 <swap_by_address>
```

这次 `lea` 只计算地址，不读取其中的整数。第一次 `push` 已把 `&b` 保存到栈上，因而可以复用 `%eax` 计算并压入 `&a`。现在知道了两次分别传了什么，但光看 `push` 还不能断定谁改了 `a`、`b`。要找写入的目标，得进入两个函数。

## 第一次交换，22 和 15 写进了哪里？

```sh
objdump -M att --no-show-raw-insn --disassemble=swap_by_value build/t01-calls
```

```asm
119d:	push   %ebp
119e:	mov    %esp,%ebp
```

栈帧是一次函数调用在栈上使用的那部分空间。刚才 `main` 先压入 22，再压入 15，`call` 又压入返回地址。这里 `push %ebp` 保存旧帧指针，`mov %esp,%ebp` 把当前栈顶设为新基准。**此时的 `%ebp` 已不再指向 main 的栈帧。**

本次 [Makefile](../Makefile) 用 `-m32 -O0 -fno-omit-frame-pointer` 构建，上面每次压栈占 4 字节。从新基准往上数，`(%ebp)` 是旧帧指针，`0x4(%ebp)` 是返回地址，再往上就是最后压入的 `x = 15` 和先压入的 `y = 22`，分别在 `0x8(%ebp)` 和 `0xc(%ebp)`。

![两次调用的参数槽、临时变量与 main 原变量对照](stack-frames.svg)

先看 `int temporary = x;`：

```asm
11ae:	mov    0x8(%ebp),%edx
11b1:	mov    %edx,-0xc(%ebp)
```

从 `x` 的参数槽取出 15，经 `%edx` 写到当前函数的 `-0xc(%ebp)`。这就是 `temporary`，它保留了即将被覆盖的旧值。

接着是 `x = y;`：

```asm
11b4:	mov    0xc(%ebp),%edx
11b7:	mov    %edx,0x8(%ebp)
```

取出 `y` 的 22。看 `11b7` 右边的目标：`0x8(%ebp)` 是 `x` 的参数槽。现在 `x` 和 `y` 都是 22，`main` 的 `a` 仍是 15。

最后是 `y = temporary;`：

```asm
11ba:	mov    -0xc(%ebp),%edx
11bd:	mov    %edx,0xc(%ebp)
```

`11bd` 把暂存的 15 写到 `0xc(%ebp)`，即 `y` 的参数槽。因此函数内部打印 `x=22 y=15`。返回时根本不需要把 `a`、`b` 恢复成旧值，因为两条赋值都没写过它们。

## 第二次交换，哪条指令真的改了 a？

```sh
objdump -M att --no-show-raw-insn --disassemble=swap_by_address build/t01-calls
```

```asm
11e0:	push   %ebp
11e1:	mov    %esp,%ebp
```

建立栈帧的方式相同，区别是这次 `0x8(%ebp)` 里装着 `x = &a`，`0xc(%ebp)` 里装着 `y = &b`。从 `int temporary = *x;` 开始，注意这里比上次多读了一次内存：

```asm
11f0:	mov    0x8(%ebp),%eax
11f3:	mov    (%eax),%eax
11f5:	mov    %eax,-0x4(%ebp)
```

`11f0` 读参数槽，`%eax` 得到的是 `&a`。`11f3` 的源是 `(%eax)`，意思是去这个地址取数，执行后 `%eax` 才变成 15。`11f5` 把 15 存进这次调用的临时变量 `-0x4(%ebp)`。

接着看 `*x = *y;`：

```asm
11f8:	mov    0xc(%ebp),%eax
11fb:	mov    (%eax),%edx
11fd:	mov    0x8(%ebp),%eax
1200:	mov    %edx,(%eax)
```

`11f8` 取出 `&b`，`11fb` 顺着它把 22 读到 `%edx`。`11fd` 重新取出 `&a` 放进 `%eax`。所以 **`1200` 的目标 `(%eax)` 就是 main 当初初始化为 15 的那个栈槽**。现在 `a` 和 `b` 都是 22，旧的 15 还在 `temporary` 里。

再看 `*y = temporary;`：

```asm
1202:	mov    0xc(%ebp),%eax
1205:	mov    -0x4(%ebp),%edx
1208:	mov    %edx,(%eax)
```

`1202` 把 `%eax` 换成 `&b`，`1205` 把暂存的 15 读到 `%edx`。`1208` 与 `1200` 的指令完全一样，但此时写入的是 `main` 的 `b`。两个指针参数本身都没被改写。

回到最先那份 `main` 的反汇编，看两次返回后为打印重新取数的指令：

```asm
1256:	mov    -0x10(%ebp),%edx
1259:	mov    -0x14(%ebp),%eax
```

```asm
1283:	mov    -0x10(%ebp),%edx
1286:	mov    -0x14(%ebp),%eax
```

两次都从 `main` 原来的位置读 `b` 和 `a`。第一次读到的仍是 `b=22、a=15`，所以第二行打印 `a=15 b=22`；第二次那两个位置已被 `1200` 和 `1208` 改写，第三行才打印 `a=22 b=15`。

**C 里的指针也是按值传递的。** 对照[每次赋值后的变量值](../details/t01-calls.md)可以看到，第一次复制的是整数，给 `x` 赋值只改变副本；第二次复制的是地址，给 `*x` 赋值改变的是这个地址指向的原变量。
