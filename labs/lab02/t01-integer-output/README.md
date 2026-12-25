# 2.1 同样的 32 位，为什么一次打印成负数，一次打印成正数？

[原题 2.1](../实验二.pdf) 要求用反汇编解释两行输出。[main.c](main.c) 里有一对特别值得跟踪的变量：`int ci = -100;`，接着是 `unsigned cu = (unsigned)ci;`。转成无符号数时，内存里的位变了吗？还是打印时对这些位的解释变了？

在服务器的 [Lab 2 目录](../README.md) 用 Makefile 的默认选项（GCC，`-m32 -O2`）构建并运行：

```sh
make -B build/t01-integer-output
./build/t01-integer-output
```

```text
signed:   ai=100 bi=-2147483648 ci=-100
unsigned: au=100 bu=2147483648 cu=4294967196
```

第一对都是 100，后两对却连正负都不同。先不猜编译器把变量放在了哪里，直接看两次打印前传了什么。

```sh
objdump -M att --no-show-raw-insn --disassemble=main build/t01-integer-output
```

```asm
107d: push   $0xffffff9c
107f: push   $0x80000000
1084: lea    -0x1fd0(%ebx),%eax
108a: push   $0x64
108c: push   %eax
108d: push   $0x2
108f: call   1040 <__printf_chk@plt>

1097: lea    -0x1fb3(%ebx),%eax
109d: push   $0xffffff9c
109f: push   $0x80000000
10a4: push   $0x64
10a6: push   %eax
10a7: push   $0x2
10a9: call   1040 <__printf_chk@plt>
```

`push` 把一个值压入栈，本例每次压入 4 字节。AT&T 语法用 `$` 表示立即数，也就是直接写在指令里的常量。先只看三个整数：两次都是 `0xffffff9c`、`0x80000000`、`0x64`。顺序为什么和 C 里相反？这份 32 位程序从右往左压入调用参数，所以第一个压入的是最后一项 `ci` 或 `cu`，最后才轮到三个整数中的第一项 `ai` 或 `au`。

再往下看，`push %eax` 传入格式串地址，`push $0x2` 是带检查的打印函数 `__printf_chk` 的额外标志，不是要打印的第四个数。编译器直接把三个整数写进了指令，因此能确认的是**两次传入的整数位模式相同**，而不是六个局部变量各有一个可观察的内存位置。

**既然整数相同，差别会不会在 `%eax` 里？** 回看两条 `lea`。AT&T 双操作数指令先写源、后写目标。`lea -0x1fd0(%ebx),%eax` 把 `%ebx` 减去 `0x1fd0` 的结果写入 `%eax`，并不读取这个地址的内容。另一次减的是 `0x1fb3`。要知道这两个地址指向什么，就得先找到 `%ebx` 的值。

往前看刚才 `main` 的反汇编：

```asm
106e: call   10f0 <__x86.get_pc_thunk.bx>
1073: add    $0x2f65,%ebx
```

`add` 之前还有一次调用。这个名字很长的小函数只做了两件事：

```sh
objdump -M att --no-show-raw-insn --disassemble=__x86.get_pc_thunk.bx build/t01-integer-output
```

```asm
10f0: mov    (%esp),%ebx
10f3: ret
```

`call` 会先把下一条指令的地址压栈。`%esp` 指向栈顶，所以 `mov (%esp),%ebx` 读出的正是返回地址。`ret` 回到 `1073`，再执行 `add`，就得到了后面两次寻址共用的基准。

程序运行时还会整体搬移。先用 `objdump` 显示的地址计算，暂时省去共同的加载偏移：

| 追踪的位置 | 计算 | 结果 |
|---|---|---|
| `1073` 执行后的 `%ebx` | `0x1073 + 0x2f65` | `0x3fd8` |
| `1084` 执行后的 `%eax` | `0x3fd8 - 0x1fd0` | `0x2008` |
| `1097` 执行后的 `%eax` | `0x3fd8 - 0x1fb3` | `0x2025` |

**这两个地址里真的是格式串吗？** 字符串常量通常放在只读数据节 `.rodata`。这次要看的是数据字节，不是指令：

```sh
objdump -s -j .rodata build/t01-integer-output
```

```text
 2000 03000000 01000200 7369676e 65643a20  ........signed:
 2010 20206169 3d256420 62693d25 64206369    ai=%d bi=%d ci
 2020 3d25640a 00756e73 69676e65 643a2061  =%d..unsigned: a
 2030 753d2575 2062753d 25752063 753d2575  u=%u bu=%u cu=%u
 2040 0a00                                 ..
```

左边是每行首字节的地址，中间每两位十六进制数代表一个字节。`0x2008` 在第一行跳过 8 字节，`73 69 67 6e` 就是 `sign`。第一串在 `0x2023` 的换行符 `0a` 后以 `00` 结束，紧接着 `0x2025` 的 `75 6e 73` 是 `uns`。把跨行的字符接起来，得到：

```text
"signed:   ai=%d bi=%d ci=%d\n"
"unsigned: au=%u bu=%u cu=%u\n"
```

现在能解释输出了。`25 64` 是 `%d`，按有符号十进制打印；`25 75` 是 `%u`，按无符号十进制打印。在本机 32 位补码表示下，最高位为 1 时，有符号值等于无符号值减去 $2^{32}$。

| 传入的位模式 | `%d` | `%u` |
|---|---:|---:|
| `0x00000064` | 100 | 100 |
| `0x80000000` | -2147483648 | 2147483648 |
| `0xffffff9c` | -100 | 4294967196 |

回到开头，`cu` 的值是 $2^{32}-100=4294967196$。C 保证转为无符号类型时按其范围取模。另一对的 `(int)bu` 则不同：`2147483648u` 超出 32 位 `int` 的范围，C11 下结果由实现定义，这次 GCC 保留了位模式。源码分别给 `%d` 和 `%u` 传了匹配的类型，不能靠随意换格式符来代替类型转换。

**最后还有一个问题：是谁读了格式串？** 两次 `call` 都指向 `1040 <__printf_chk@plt>`。`@plt` 表示过程链接表中的跳板，负责把调用转交给外部函数。看它的入口，再查动态重定位表里对应的符号：

```sh
objdump -M att --no-show-raw-insn -d -j .plt build/t01-integer-output
objdump -R build/t01-integer-output | grep printf
```

```asm
00001040 <__printf_chk@plt>:
1040: jmp    *0x10(%ebx)
```

```text
00003fe8 R_386_JUMP_SLOT   __printf_chk@GLIBC_2.3.4
```

`*` 表示间接跳转。处理器到 `0x3fd8 + 0x10 = 0x3fe8` 对应的位置读取目标地址，再跳过去。重定位表证实这个地址槽属于 `__printf_chk`。所以 `1040` 是程序里的转接入口，不是 libc 中实现格式化输出的函数体。静态反汇编能确定槽的位置，但要确认运行时实际跳到了哪里，还得看一次执行。

## 进阶：用 GDB 跟完第二次调用

选第二次是因为第一次调用可能还要经过动态链接器解析符号。我们只想看一次调用怎样进入 libc 再返回，不必跟踪 libc 内部的每条指令。

从刚才的 `main` 反汇编再截三行：

```asm
00001060 <main>:
10a9: call   1040 <__printf_chk@plt>
10ae: add    $0x20,%esp
```

第一个断点放在 `call` 本身，停下时还没执行调用；第二个放在紧随其后的 `add`，停下时调用已返回。减去 `main` 的起点 `0x1060`，偏移分别为 `0x49` 和 `0x4e`。用函数名加偏移，就不用猜本次加载地址。

```sh
gdb -q build/t01-integer-output
```

进入 GDB 后按顺序输入（服务器实测用 `-batch` 和 `-ex` 依次执行相同命令）：

```gdb
set disassembly-flavor att
start
break *main+0x49
break *main+0x4e
continue
x/i $pc
x/s $eax
si
x/i $pc
si
x/i $pc
info symbol $pc
continue
x/i $pc
continue
```

`start` 先停到 `main`。`continue` 恢复执行，直到遇到断点或程序结束；`si` 只执行一条机器指令，遇到调用会跟进去。`x/i $pc` 查看下一条要执行的指令，`x/s $eax` 把寄存器里的地址当作字符串起点。这里的 `$pc`、`$eax` 是 GDB 表达式中的寄存器写法。

以下是同一次运行的关键输出：

```text
=> 0x565560a9 <main+73>: call   0x56556040 <__printf_chk@plt>
0x56557025: "unsigned: au=%u bu=%u cu=%u\n"
=> 0x56556040 <__printf_chk@plt>: jmp    *0x10(%ebx)
=> 0xf7e973f0 <__printf_chk>: endbr32
__printf_chk in section .text of /lib/i386-linux-gnu/libc.so.6
=> 0x565560ae <main+78>: add    $0x20,%esp
```

第一处断点验证了 `%eax` 指向第二条格式串。第一次 `si` 执行 `call`，停在程序自己的跳板；第二次执行 `jmp`，`info symbol $pc` 确认此时位于 libc 的 `__printf_chk`。再用 `continue` 就能在返回后的 `add` 停住。若从第一个断点直接 `continue` 到第二个，只能看到调用前后，无法凭这两个停点确认中间经过了哪个函数。
