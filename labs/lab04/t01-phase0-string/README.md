# 2.1 字符串 phase0（必做）

[实验四 2.1](../实验四.pdf) 指定的是随题程序的 phase0。配套的[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)规定：程序从标准输入或唯一命令行参数指定的文件逐行读入，只有与阶段要求的字符串逐字符一致才算通过。下面的地址和输出来自 2026-12-26 在 SSH 服务器上对仓库中原始 `materials/bomb` 的复核。

## 一行文本怎样传到 phase0

[主程序](../materials/bomb.c)第 73–74 行：

```c
input = read_line();
if( phase_0(input) ) {
```

`read_line()` 返回 `char *`，返回值先存入 `input`，再整体作为实参传入。查看 `main` 中这段的机器指令：

```sh
objdump -M att --no-show-raw-insn --disassemble=main materials/bomb
```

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

`%eax` 里是 `read_line()` 返回的地址，`push -0xc(%ebp)` 把这个指针压栈。因此 `phase_0` 收到的实参是一行的地址，不是行内容的副本。`call` 返回后，`test %eax,%eax` 按返回值选择分支：返回 0 就跳到 `0x8049320`，跳过成功消息；返回非零才会在 `0x8049313` 打印地址 `0x804a0ac` 处的文字。用 GDB 读取该地址，得到 `"Well done! You seem to have warmed up!"`。所以 **phase_0 返回 0 与返回非零，主程序会走不同分支**。

## phase0 只做一种比较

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

`push` 从右向左传参：先压入常量地址 `0x804a1e0`，再压入 `0x8(%ebp)` 指向的输入行，最后调用 `strings_not_equal`。返回后 `test %eax,%eax`：只要返回值不是 0，就调用 `explode_bomb`，再让 `phase_0` 返回 0；返回值为 0 时跳到 `0x804947d`，把 `%eax` 设为 1 再返回。**这个函数名是“不相等”：两条字符串相等时返回 0，不相等时返回 1。**因此 `phase_0` 的成功值是 1，不是比较函数的返回值。

## 0x804a1e0 指向哪一行

```sh
objdump -s -j .rodata materials/bomb
```

```text
 804a1e0 41207465 7874206c 696e6520 69732061  A text line is a
 804a1f0 20736571 75656e63 65206f66 20415343   sequence of ASC
 804a200 49492063 68617261 63746572 732e0025  II characters..%
```

`.rodata` 中从 `0x804a1e0` 起依次是 `41 20 74 65 78 74 ...`，也就是 `A text line is a sequence of ASCII characters.`；最后一个字符句点位于 `0x804a20d`，紧接着的 `0x804a20e` 是零字节。这条 C 字符串共 46 个字符。GDB 的 `x/s 0x804a1e0` 会把它作为一个完整字符串显示出来，并与 `0x804a1e0` 处的字节一致。字符串没有引号、前导或尾随空格；大小写、单词间的空格和末尾的句点都在比较内容里。

## strings_not_equal 比较哪些字节

先看函数的前半段。它分别用 `0x8(%ebp)` 和 `0xc(%ebp)` 指向的两条字符串调用 `string_length`：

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

`string_length` 从传入的地址开始逐字节读入，用 `movzbl` 取无符号字节，再用 `test %al,%al` 检查是否为零；计数在遇到结束标记前每次加一。上面的代码把第一次测得的长度留在 `%ebx`，把第二次的结果留在 `%eax`。`cmp %eax,%ebx` 后若两者不相等，`je` 不成立，函数直接返回 1。

长度相等时，函数进入逐字节比较：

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

两个指针每轮各加一，再比较下一个字节。遇到不同的字节就返回 1；当前字节是零时循环结束，返回 0。字符个数在前面已经核对过，所以能返回 0 的情况就是 46 个字符以及结尾的零都与常量一致。把字母改成另一种大小写、删去一个空格或删去句点都会使这个函数返回 1。

## 取出这行文本

[phase0 的解题脚本](solve.py) 只有一行 `print`，它打印的正是从只读数据节读出的字符串：

```sh
python3 t01-phase0-string/solve.py
```

```text
A text line is a sequence of ASCII characters.
```

写进文件时，`print` 会在 46 个字符后再写一个换行，所以 `build/t01-phase0.txt` 是 47 字节。这个换行只用来把本题输入和下一阶段的输入分开，不进入字符串比较。

## 用原程序验证

在 `labs/lab04` 目录重新生成七个阶段的文本，再交给原始炸弹程序：

```sh
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

```text
Welcome to my fiendish little bomb. You have 7 phases with
which to blow yourself up. Have a nice day!
Well done! You seem to have warmed up!
Phase 1 defused. How about the next one?
That's number 2.  Keep going!
Halfway there!
So you got that one.  Try this one.
Good work!  On to the next...
Congratulations! You've defused the bomb!
```

文件的第一行就是上面那 46 个字符的文本，这一次运行的第一个成功消息来自 `main` 的 `0x8049313` 分支；其余行对应后面的阶段。为了只看 phase0 的判断，把第一行末尾的句点删掉，保留其余六行不变：

```sh
sed '1s/\.$//' build/phase0-6.txt > /tmp/lab04-phase0-wrong.txt
./materials/bomb /tmp/lab04-phase0-wrong.txt
```

```text
Welcome to my fiendish little bomb. You have 7 phases with
which to blow yourself up. Have a nice day!

BOOM!!!
The bomb has blown up.
Phase 1 defused. How about the next one?
...
Congratulations! You've defused the bomb!
```

删去句点后长度为 45，`strings_not_equal` 在长度比较处就返回 1，于是 `phase_0` 调用 `explode_bomb`。题面已说明爆炸不会终止程序：它继续读入后面的六行，所以仍可看到后六个阶段成功的消息。**这次进程最后也以状态 0 退出，因此不能把退出码当成本阶段通过的标志；要看是否出现 `Well done! You seem to have warmed up!`。**

## 在 GDB 中确认比较入口

以下是在同一次构建上运行 `gdb -q materials/bomb` 后依次输入的命令：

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

`0x804945d` 是 `push $0x804a1e0` 的地址，此时函数序言已经执行完，栈帧中的 `$ebp` 可用于取参数。`0x804946a` 是 `call strings_not_equal` 的下一条指令，停在这里时调用已经返回，`%eax` 中就是比较结果。关键输出为：

```text
Breakpoint 1, 0x0804945d in phase_0 ()
0x804c260 <input_strings>:	"A text line is a sequence of ASCII characters."
0x804a1e0:	"A text line is a sequence of ASCII characters."
Breakpoint 2, 0x0804946a in phase_0 ()
$1 = 0
```

两处 `x/s` 显示输入行和只读常量指向相同文本；第一个断点处的 `x/s` 用的是 `$ebp+8` 中保存的参数指针。调用返回后 `%eax` 为 0，`test` 便使 `je` 成立，从而进入把 `%eax` 置 1 的成功分支。继续运行后程序打印 `Well done! You seem to have warmed up!` 并读入下一行；若把第一行换成上面删掉句点的版本，同一断点处会看到 `%eax` 为 1，程序进入 `explode_bomb`。

[源码](solve.py) · [配套的简短说明](../details/t01-phase0-string.md) · [实验目录](../README.md)
