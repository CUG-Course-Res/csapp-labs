# phase0：一行输入要和哪串字符完全相同？

[实验四 2.1](../实验四.pdf)的第一关只做一次字符串比较。没读过[实验四 README](../README.md)的“第 0 步”的话，先看一下：`phase_n` 的返回值决定主程序打印成功还是爆炸，而我们要从反汇编顺着 `main` 的调用把条件读出来。下面从 `main` 调用 `phase_0` 的地方开始。

## 先看 `main` 怎样使用 `phase_0` 的返回值

```sh
objdump -M att --no-show-raw-insn --disassemble=main materials/bomb
```

在输出里找到 `phase_0` 的调用。把这一段单独抄出来，逐行看：

```asm
80492f1: call   8049d86 <read_line>
80492f6: mov    %eax,-0xc(%ebp)
80492f9: sub    $0xc,%esp
80492fc: push   -0xc(%ebp)
80492ff: call   8049454 <phase_0>
8049304: add    $0x10,%esp
8049307: test   %eax,%eax
8049309: je     8049320 <main+0xee>
804930b: call   8049ef2 <phase_defused>
8049310: sub    $0xc,%esp
8049313: push   $0x804a0ac
8049318: call   8049090 <puts@plt>
804931d: add    $0x10,%esp
```

- `call read_line` 读完一行，**返回的字符串首地址放在 `%eax`**；下一条 `mov %eax,-0xc(%ebp)` 把它存进局部变量。
- 接着 `push -0xc(%ebp)` 把“输入行的地址”压到栈上，作为 `phase_0` 的参数；`call phase_0` 的返回值又回到了 `%eax`。
- `test %eax,%eax` 检查这个返回值是否为 0：`je` 的意思是看到 0 就跳到 `0x8049320`。也就是说，**`phase_0` 返回 0 时根本不打印成功消息**。
- 返回值非零时，程序才执行 `push $0x804a0ac` 和 `call puts`。用 GDB 读一下这个地址，它写着 `"Well done! You seem to have warmed up!"`。中间的 `phase_defused` 和这里的对错判断无关，先不用管它。
- 两处 `sub`/`add $0x10,%esp` 是给调用的参数腾出栈空间、用完再清掉。真正决定走向的是 `test` 和 `je` 两行。

所以 **phase0 要返回非零值才通过**。接下来看 `phase_0` 在什么情况下会给出这个值。

## 进入 `phase_0`：它把两样东西交给比较函数

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_0 materials/bomb
```

```asm
08049454 <phase_0>:
 8049454: push   %ebp
 8049455: mov    %esp,%ebp
 8049457: sub    $0x8,%esp
 804945a: sub    $0x8,%esp
 804945d: push   $0x804a1e0
 8049462: push   0x8(%ebp)
 8049465: call   8049c61 <strings_not_equal>
 804946a: add    $0x10,%esp
 804946d: test   %eax,%eax
 804946f: je     804947d <phase_0+0x29>
 8049471: call   8049ec9 <explode_bomb>
 8049476: mov    $0x0,%eax
 804947b: jmp    8049482 <phase_0+0x2e>
 804947d: mov    $0x1,%eax
 8049482: leave
 8049483: ret
```

开头的 `push %ebp` 和 `mov %esp,%ebp` 保存调用者的帧指针并建立自己的栈帧。因为返回地址和旧 `%ebp` 各占四字节，**第一个参数就在 `0x8(%ebp)`**，它是一个 `char *`，也就是刚才 `read_line` 得到的那行文字的地址。

`push $0x804a1e0` 压入一个固定的内存地址；`push 0x8(%ebp)` 再压入输入地址。两次 `push` 之后调用 `strings_not_equal`，所以它要比较的是“输入”和 `0x804a1e0` 处的字符串。调用返回后：

- `test %eax,%eax` 为 0 → `je` 跳到 `0x804947d`，执行 `mov $0x1,%eax`，最后 `leave; ret` 把 1 返回给 `main`。这就是成功。
- 返回值不为 0 → 不是跳到成功处，而是调用 `explode_bomb`，然后令 `%eax = 0`，让 phase0 返回失败。
- `add $0x10,%esp` 清掉刚才压入的两个参数；`leave` 恢复调用者的栈帧，`ret` 回到 `main`。

这里容易绕住的只有一点：`strings_not_equal` 的名字叫“不相等”，**它返回 0 才表示两条字符串相等**。phase0 正是把这个 0 翻成了自己的 1。

## 再读 `strings_not_equal`：它先量长度，再逐字节比较

```sh
objdump -M att --no-show-raw-insn --disassemble=strings_not_equal materials/bomb
```

前半段：

```asm
8049c68: push   0x8(%ebp)
8049c6b: call   8049c35 <string_length>
8049c73: mov    %eax,%ebx
8049c75: push   0xc(%ebp)
8049c78: call   8049c35 <string_length>
8049c80: cmp    %eax,%ebx
8049c82: je     8049c8b <strings_not_equal+0x2a>
8049c84: mov    $0x1,%eax
```

`0x8(%ebp)` 和 `0xc(%ebp)` 是调用者传来的两个字符串地址（输入、常量）。它分别调用 `string_length`：第一次测得的长度放进 `%ebx`，第二次的结果在 `%eax`。`cmp %eax,%ebx` 比较这两个长度，`je` 在两数相等时跳到 `0x8049c8b`；若不等，就直接执行 `mov $0x1,%eax`，返回“不相等”。

长度相等以后，程序回到 `0x8049c8b` 把两个地址存到局部变量，再进入下面的循环：

```asm
8049c99: mov    -0x8(%ebp),%eax
8049c9c: movzbl (%eax),%edx
8049c9f: mov    -0xc(%ebp),%eax
8049ca2: movzbl (%eax),%eax
8049ca5: cmp    %al,%dl
8049ca7: je     8049cb0 <strings_not_equal+0x4f>
8049ca9: mov    $0x1,%eax
8049cae: jmp    8049cc7 <strings_not_equal+0x66>
8049cb0: addl   $0x1,-0x8(%ebp)
8049cb4: addl   $0x1,-0xc(%ebp)
8049cb8: mov    -0x8(%ebp),%eax
8049cbb: movzbl (%eax),%eax
8049cbe: test   %al,%al
8049cc0: jne    8049c99 <strings_not_equal+0x38>
8049cc2: mov    $0x0,%eax
```

`movzbl (%eax),%edx` 是“把 `%eax` 这个地址里的一个字节读出来，放进 `%edx`，高位补零”。两侧各读一个字节，用 `cmp %al,%dl` 比较；字节不同就设 `%eax = 1` 返回。相同则两个指针各加一，读下一个字节；`test %al,%al` 检查当前字节是不是结尾的零，不是就回到循环开头，是零才走到 `mov $0x0,%eax`，返回 0。

它依赖的 `string_length` 也可以用同一条命令拆开看：

```sh
objdump -M att --no-show-raw-insn --disassemble=string_length materials/bomb
```

它做的事情是：用一个指针沿内存读字节（`movzbl (%eax),%eax`），再用 `test %al,%al` 判断是否遇到零；遇到零就把计数（初始为 0，每读一个非零字节加一）放进 `%eax` 返回。所以长度不包含结尾零，也不受后面未使用的缓冲区影响。

到这里，phase0 的要求就变成了：**整行字符串的长度要和常量相同，而且每一个字节都要相同**。

## 地址 `0x804a1e0` 的内存里是什么

直接用 GDB 按字符串显示那个地址：

```sh
gdb -q -batch -ex 'x/s 0x804a1e0' materials/bomb
```

```text
0x804a1e0:	"A text line is a sequence of ASCII characters."
```

也可以运行 `objdump -s -j .rodata materials/bomb`。`-s` 是按地址显示每一段的原始字节，`-j .rodata` 表示只看只读数据节（字符串等常量通常放在这里）。找到地址 `804a1e0` 那行，右边会显示：

```text
 804a1e0 41207465 7874206c 696e6520 69732061  A text line is a
 804a1f0 20736571 75656e63 65206f66 20415343   sequence of ASC
 804a200 49492063 68617261 63746572 732e0025  II characters..%
```

逐字节读，从 `A` 开始，到 `0x804a20d` 的句点为止，共 46 个字符；`0x804a20e` 是结尾的零。它就相当于 C 字面量 `"A text line is a sequence of ASCII characters."`。**大小写、单词之间的空格、最后的句点都属于比较内容**，少一个或改一个都会使比较函数返回 1。

## 把这一行输给原程序

先不用 `solve.py`，也不用一次就把七个答案都准备好。直接运行：

```sh
./materials/bomb
```

看到 `Welcome...` 后，把这一行原样输入，按回车：

```text
A text line is a sequence of ASCII characters.
```

如果屏幕上紧接着出现：

```text
Well done! You seem to have warmed up!
```

就说明 phase0 返回了 1，我们刚才整条推理是对的。程序这时会停在等待第二关输入的位置；按 `Ctrl+C` 可以先退出。

`t01-phase0-string/solve.py` 里只有一句 `print("A text line is a sequence of ASCII characters.")`。它只是把已经推出来的答案保存成文件，方便一次跑完七关；`build/phase0-6.txt` 也是七个答案各一行。**它们是做完这一关之后的收纳工具，不是推导的起点。**

## 想再看一眼寄存器和内存

在 `phase_0` 把常量地址压栈的前一刻和比较函数返回后各设一个断点：

```gdb
set pagination off
break *0x804945d
run build/phase0-6.txt
x/s *(char **)($ebp+8)
x/s 0x804a1e0
break *0x804946a
continue
p $eax
continue
```

`0x804945d` 是 `push $0x804a1e0` 的地址，此时 `$ebp+8` 里保存着输入指针；两个 `x/s` 指向的字符串相同。`0x804946a` 是 `call strings_not_equal` 的下一条指令，`%eax` 是它的返回值。这次输出 `$1 = 0`，所以 `test` 后 `je` 会成立，走进 `mov $0x1,%eax` 的成功分支。如果把第一行的句点删掉，同一个断点处会看到 `%eax = 1`，随后调用 `explode_bomb`。

[源码](solve.py) · [补充说明](../details/t01-phase0-string.md) · [下一关 phase1](../t02-phase1-float/README.md) · [实验目录](../README.md)
