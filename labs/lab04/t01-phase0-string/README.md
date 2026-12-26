# 2.1 字符串 phase0（必做）：一行文本要和什么比较？

[实验四 2.1](../实验四.pdf) 指定的是随题程序的 phase0。配套的[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)规定，程序从标准输入或唯一命令行参数指定的文件逐行读入，每一行交给一个阶段检查。下面的地址和输出来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 先看 phase_0 收到什么

[主程序](../materials/bomb.c)第 73–74 行只做两件事：

```c
input = read_line();
if( phase_0(input) ) {
```

再反汇编 `main`，确认传进去的是哪类值：

```sh
objdump -M att --no-show-raw-insn --disassemble=main materials/bomb
```

```asm
80492f1: call   8049d86 <read_line>
...
80492fc: push   -0xc(%ebp)
80492ff: call   8049454 <phase_0>
...
8049307: test   %eax,%eax
8049309: je     8049320 <main+0xee>
...
8049313: push   $0x804a0ac
8049318: call   8049090 <puts@plt>
```

`read_line()` 返回的是地址，`push -0xc(%ebp)` 把这个地址压栈传给 `phase_0`。函数返回后，`test %eax,%eax` 为 0 就跳过成功消息；非零才会执行 `puts`，读取 `0x804a0ac` 处的字符串。GDB 读出的那句话是 `"Well done! You seem to have warmed up!"`。因此 **phase_0 返回 1 才是成功**。

## phase_0 调用了谁

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_0 materials/bomb
```

```asm
08049454 <phase_0>:
...
 804945d: push   $0x804a1e0
 8049462: push   0x8(%ebp)
 8049465: call   8049c61 <strings_not_equal>
 804946a: add    $0x10,%esp
 804946d: test   %eax,%eax
 804946f: je     804947d <phase_0+0x29>
 8049471: call   8049ec9 <explode_bomb>
...
 804947d: mov    $0x1,%eax
...
```

`push` 从右向左传参：先压入常量地址 `0x804a1e0`，再压入 `0x8(%ebp)` 指向的输入行。比较函数返回 0 时，`test` 为零，`je` 跳到 `0x804947d`，把 `%eax` 置 1；返回非零则调用 `explode_bomb`，最后让 `phase_0` 返回 0。**`strings_not_equal` 的名字本身就是反过来的：两条字符串相等时返回 0。**所以 phase_0 的 1 不是比较函数的返回值，而是它把“比较相等”翻译成的阶段结果。

## 0x804a1e0 里放的是哪一行

```sh
objdump -s -j .rodata materials/bomb
```

```text
 804a1e0 41207465 7874206c 696e6520 69732061  A text line is a
 804a1f0 20736571 75656e63 65206f66 20415343   sequence of ASC
 804a200 49492063 68617261 63746572 732e0025  II characters..%
```

从 `0x804a1e0` 开始逐字节读，得到 `A text line is a sequence of ASCII characters.`。句点在 `0x804a20d`，零字节在 `0x804a20e`，所以 C 字符串长度是 46。字母大小写、单词之间的空格和最后的句点都在比较范围内；没有前导或尾随空格。

## strings_not_equal 怎样比完这一行

先用 `string_length` 量两条字符串的长度：

```asm
8049c68: push   0x8(%ebp)
8049c6b: call   8049c35 <string_length>
8049c73: mov    %eax,%ebx
...
8049c75: push   0xc(%ebp)
8049c78: call   8049c35 <string_length>
...
8049c80: cmp    %eax,%ebx
8049c82: je     8049c8b <strings_not_equal+0x2a>
8049c84: mov    $0x1,%eax
```

`string_length` 用 `movzbl` 逐字节读取，`test %al,%al` 遇到零就停，计数不包含零。第一次长度留在 `%ebx`，第二次在 `%eax`；长度不等就直接返回 1。长度相等时，循环继续比较每一个字节：

```asm
8049c99: mov    -0x8(%ebp),%eax
8049c9c: movzbl (%eax),%edx
...
8049ca5: cmp    %al,%dl
8049ca7: je     8049cb0 <strings_not_equal+0x4f>
...
8049cb0: addl   $0x1,-0x8(%ebp)
8049cb4: addl   $0x1,-0xc(%ebp)
8049cb8: mov    -0x8(%ebp),%eax
8049cbb: movzbl (%eax),%eax
8049cbe: test   %al,%al
8049cc0: jne    8049c99 <strings_not_equal+0x38>
8049cc2: mov    $0x0,%eax
```

两个指针每一轮各加一；出现不同字节就返回 1，读到零才返回 0。因此只有 46 个字符全部相同，连最后的零也对上，才会出现成功分支。

## 生成答案，再让原程序确认

[phase0 的解题脚本](solve.py) 只有一句 `print`，它写出从只读数据节读到的字符串：

```sh
python3 t01-phase0-string/solve.py
```

```text
A text line is a sequence of ASCII characters.
```

`print` 还会补一个换行，因此写进 `build/t01-phase0.txt` 的是 47 字节：46 个字符加分隔下一阶段的分隔符。`build/phase0-6.txt` 的七行都填好后，在 `labs/lab04` 目录运行：

```sh
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

```text
Welcome to my fiendish little bomb. You have 7 phases with
which to blow yourself up. Have a nice day!
Well done! You seem to have warmed up!
...
Congratulations! You've defused the bomb!
```

第一句成功消息正对应 `main` 的 `0x8049313` 分支。再看删掉句点的反例：

```sh
sed '1s/\.$//' build/phase0-6.txt > /tmp/lab04-phase0-wrong.txt
./materials/bomb /tmp/lab04-phase0-wrong.txt
```

```text
Welcome to my fiendish little bomb. You have 7 phases with
which to blow yourself up. Have a nice day!

BOOM!!!
The bomb has blown up.
...
```

长度从 46 变成 45，`strings_not_equal` 在长度比较处返回 1，`phase_0` 于是调用 `explode_bomb`。题面说过，引爆不会终止程序，所以它继续处理剩下六行；这次退出状态仍是 0。是否通过要看有没有 `Well done! You seem to have warmed up!`，不能只看退出码。

## 在 GDB 里看两个地址和返回值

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

```text
Breakpoint 1, 0x0804945d in phase_0 ()
0x804c260 <input_strings>:	"A text line is a sequence of ASCII characters."
0x804a1e0:	"A text line is a sequence of ASCII characters."
Breakpoint 2, 0x0804946a in phase_0 ()
$1 = 0
```

在 `0x804945d`，`$ebp+8` 里的参数指针和常量地址 `0x804a1e0` 指向同一串文字。`0x804946a` 是 `call strings_not_equal` 的下一条指令，此时 `%eax = 0`，正是“不相等”函数的相等结果；`test` 会让 `je` 成立，随后进入把 `%eax` 设为 1 的分支。若第一行是删去句点的版本，同一断点处 `%eax` 为 1。

phase0 的成功只说明一行文本比较通过。下一关 [phase1](../t02-phase1-float/README.md) 把关注点从整条字符串移到一个 `double` 的位模式上。

[源码](solve.py) · [补充说明](../details/t01-phase0-string.md) · [实验目录](../README.md)
