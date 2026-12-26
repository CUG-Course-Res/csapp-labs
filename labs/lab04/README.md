# 实验四　二进制程序逆向工程

[课程原题](实验四.pdf) · [题目说明](materials/题目_二进制逆向工程.pdf) · [bomb.c](materials/bomb.c) · [原始程序](materials/bomb)

按课程页的作业清单，2.1 phase0、2.2 phase1 是必做，2.3 phase2 是选做；phase3–6 作为扩展保留。不要被关卡数量吓到：七关都可以按下面这一条思路推出来。

## 第 0 步：我们先在读什么

我们平时写的 C 文件会被编译器翻译成机器码，放进 `.o` 目标文件；再经过链接，得到可执行程序。到了机器码这一层，源代码里的变量名、类型、注释、`if` 和 `for` 的写法都不再原样存在，留下的是**指令、寄存器、栈、地址和跳转**。这个实验只给了我们 main 的源码 `materials/bomb.c`，七个 `phase_*` 的 C 源码没有给；它们只存在于编译好的 `materials/bomb` 里。反汇编就是把这些机器指令重新写出来，让我们根据调用关系、参数和分支反推原程序的要求。

每次检查一关的规则都相同：`main` 读一行文字，把它的地址传给 `phase_n(input)`；`phase_n` 的返回值放在 `%eax`。C 里的 `if (phase_n(input))` 会被编译成 `test %eax,%eax` 加一条条件跳转：返回 0 就跳过成功消息，返回非零才用 `puts` 打印这个阶段的一句“通过”。所以**怎么知道我们的输入对不对？不用先写 Python，直接把输入交给 `materials/bomb`，看它打印成功消息还是 `BOOM!!!`。** 程序自己的输出就是判据。

这个 `bomb` 是已经编译好的 32 位 Linux 程序，要在 SSH 服务器上运行；下面的命令都在 `labs/lab04` 目录执行。

## 读反汇编前只用认识这几样

- `%esp` 是栈顶，`%ebp` 是当前函数的栈帧基准。参数在栈上，第一个参数常写作 `0x8(%ebp)`，第二个是 `0xc(%ebp)`。
- `%eax` 常放函数的返回值；`%eip` 是下一条要执行的指令地址。
- `call 地址` 会先把下一条指令的地址压栈，再跳去执行那个函数；`ret` 从栈里取出返回地址跳回去。
- AT&T 写法是“源在左、目标在右”：`mov %eax,-0xc(%ebp)` 把寄存器里的值写进内存。
- `test %eax,%eax` 只看 `%eax` 是不是 0；下一条 `je`（jump if equal）在结果为 0 时跳走。`cmp A,B` 比较 A 与 B，相等时 `je` 也跳走。

## 拿第一关 phase0 走一遍

先反汇编 `main`，在输出里找 `call ... <phase_0>` 这一行。它前面用 `push -0xc(%ebp)` 把 `read_line()` 返回的字符串地址压到栈上；调用以后用 `test %eax,%eax` 和 `je` 判断返回值：返回 0 就跳过成功消息，非零才在 `0x8049313` 把地址 `0x804a0ac` 处的文字用 `puts` 打印出来。那行字是 `Well done! You seem to have warmed up!`。由此可见，**要过关，phase0 必须返回非零**。

接着反汇编 `phase_0`。它先把地址 `0x804a1e0` 压栈，再把 `0x8(%ebp)`（也就是调用者传来的输入地址）压栈，调用 `strings_not_equal`。这个函数名说的是“不相等”：两条字符串相等时它返回 0。`phase_0` 在它返回 0 时跳到 `0x804947d` 把 `%eax` 设为 1；反之为 1 就调用 `explode_bomb`。所以问题变成：**输入要和 `0x804a1e0` 处的字符串完全相同。**

再反汇编 `strings_not_equal`。它先用 `string_length` 分别量两条字符串的长度，长度不同就返回 1；长度相同才逐字节比较，字符不同就返回 1，读到结尾的零才返回 0。这里的零就是“相等”。于是我们只要去内存里看 `0x804a1e0` 里存了什么：在 GDB 里 `x/s 0x804a1e0`，或者用 `objdump -s -j .rodata materials/bomb` 看只读数据节。那里是：

```text
A text line is a sequence of ASCII characters.
```

把这行文字输给 `./materials/bomb`（可以在它等待输入时直接打进去），看到 `Well done! You seem to have warmed up!` 就说明推理对了。空格、大小写和最后的句点都不能变。程序随后会继续等下一关，这时按 `Ctrl+C` 退出即可。

刚才这条线可以概括成：

```text
main 怎样用 phase_0 的返回值决定是否成功
  → phase_0 把输入和哪个地址交给 strings_not_equal
  → strings_not_equal 根据长度和每个字节判断相等
  → 那个地址的内存里是哪一串字符
  → 把这一串输给原程序，看它是否打印成功消息
```

七关都用同样的读法，只是每关的“比较”换成了浮点数、循环、跳转表、递归、查表和链表。下面的页面从这一条线接着讲；每条命令和每一小段汇编对应什么，都在页面里说明。

1. [phase0（必做）：一行字符串要和什么比较？](t01-phase0-string/README.md)
2. [phase1（必做）：两个整数怎样表示一个 double？](t02-phase1-float/README.md)
3. [phase2（选做）：九个整数要满足什么关系？](t03-phase2-loop/README.md)
4. [phase3（扩展）：分支编号等于分支结果吗？](t04-phase3-switch/README.md)
5. [phase4（扩展）：递归调用返回的值代表什么？](t05-phase4-arithmetic/README.md)
6. [phase5（扩展）：查表时下标和值有什么区别？](t06-phase5-chain/README.md)
7. [phase6（扩展）：链表中的顺序由什么决定？](t07-phase6-arguments/README.md)

每篇末尾的“补充说明”还用一个更小的演算核对同一关里的关键数字。做完推理以后，`solve.py` 和 `build/phase0-6.txt` 只是把已经得到的答案收集起来、方便批量验证；它们不是用来发现答案的。
