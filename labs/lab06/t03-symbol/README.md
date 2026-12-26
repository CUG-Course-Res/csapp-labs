# Phase 3（附件扩展）　新增一个数组，原函数为什么会用它？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [main.c](main.c)

phase 3 不允许改原来的 `materials/phase3.o`，只允许另做一个模块，再把它和 `main.o`、`phase3.o` 一起链接。链接后的程序要输出这套附件的示例学号 `191220086`（不是当前学号 `20241003223`，两者用的是不同来源的学号）。先不急着写数组：先看原模块访问了哪个符号，以及它准备怎样使用这个符号。

## 原模块缺的是哪一个符号

```sh
nm materials/phase3.o
```

```text
00000000 T do_phase
00000100 C NQqPQyqUth
00000004 D phase
00000000 D phase_id
         U putchar
```

`T` 表示 `.text` 中的函数。第二行的 `C` 是 **common symbol**（公共符号）：`phase3.o` 只是声明“有一个叫 `NQqPQyqUth` 的全局数组，大小 0x100 字节”，自己并没有给出内容。`nm` 对 common 符号把大小放在地址那一列，所以这里是 `0x100`，等于 256 字节。数组以后要由另一个目标文件来定义，链接器再把两边的引用接起来。

## 原函数怎样把九个字符查成九个数字

```sh
objdump -M att -dr materials/phase3.o
```

`do_phase` 开头先用三条 `mov` 在栈上放了一个字符串：

```asm
   6: c7 45 ea 79 7a 67 69   movl   $0x69677a79,-0x16(%ebp)
   d: c7 45 ee 75 68 6e 62   movl   $0x626e6875,-0x12(%ebp)
  14: 66 c7 45 f2 65 00      movw   $0x65,-0xe(%ebp)
```

IA-32 是小端序，`movl` 的立即数最低位字节写到最低地址。把三条指令写入的字节依次接起来：

```text
79 7a 67 69  75 68 6e 62  65 00
 y  z  g  i   u  h  n  b   e  \0
```

这就是字符串 `yzgiuhnbe` 和结尾零。后面用 `-0xc(%ebp)` 保存下标，初值是 0；先跳到 `0x4b` 的条件判断：

```asm
  1a: c7 45 f4 00 00 00 00   movl   $0x0,-0xc(%ebp)
  21: eb 28                  jmp    4b <do_phase+0x4b>
  23: 8d 55 ea               lea    -0x16(%ebp),%edx
  26: 8b 45 f4               mov    -0xc(%ebp),%eax
  29: 01 d0                  add    %edx,%eax
  2b: 0f b6 00               movzbl (%eax),%eax
  2e: 0f b6 c0               movzbl %al,%eax
  31: 0f b6 80 00 00 00 00   movzbl 0x0(%eax),%eax
                            34: R_386_32 NQqPQyqUth
  38: 0f be c0               movsbl %al,%eax
  3b: 83 ec 0c               sub    $0xc,%esp
  3e: 50                     push   %eax
  3f: e8 fc ff ff ff         call   40 <do_phase+0x40>
                            40: R_386_PC32 putchar
  44: 83 c4 10               add    $0x10,%esp
  47: 83 45 f4 01            addl   $0x1,-0xc(%ebp)
  4b: 8b 45 f4               mov    -0xc(%ebp),%eax
  4e: 83 f8 08               cmp    $0x8,%eax
  51: 76 d0                  jbe    23 <do_phase+0x23>
```

这一段是完整的查表循环：

- `lea -0x16(%ebp),%edx` 取字符串首地址；`mov -0xc(%ebp),%eax` 取下标；`add %edx,%eax` 得到 `&字符串[i]`；`movzbl (%eax),%eax` 读出一个字符的 ASCII 值（高位补零）；下一条 `movzbl %al,%eax` 再做一次零扩展，保证它作为下标时只有 0 到 255 的范围。
- 下一行 `movzbl 0x0(%eax),%eax` 的下方带着 `R_386_32 NQqPQyqUth`：链接器会把这个 32 位基址填成整个数组的地址，运算时再以 `%eax` 里刚读到的字符值作下标。也就是读取 `NQqPQyqUth[字符]`。这一行在未链接的 `.o` 里显示基址为 `0x0`，不要把它误认为常量零。
- `movsbl %al,%eax` 把取出的字节按有符号扩展到 32 位，然后 `sub`/`push`/`call putchar` 把这个值作为参数传给 `putchar`（它只需要一个 `int`），`add $0x10,%esp` 在返回后清栈。
- `addl $1,-0xc(%ebp)` 让下标加一。`cmp $0x8,%eax` 后跟无符号的 `jbe`：只要当前下标不超过 8 就继续，所以循环的输入下标是 0 到 8，恰好九个字符。循环结束后再 `putchar(10)` 输出换行。

所以程序不是按 `main.c` 中初始化的书写顺序输出的：它按原函数里这九个字符的顺序，逐个去查 `NQqPQyqUth`。数组有 256 个元素，只表示下标范围可以到 255；循环只走九次，输出长度就被固定成了九。

## 目标九字符对应哪些数组下标

要得到 `191220086`，按 `yzgiuhnbe` 的顺序逐位配对：

| 原函数依次读到的字符 | y | z | g | i | u | h | n | b | e |
|---|---|---|---|---|---|---|---|---|---|
| 应查出的字符 | 1 | 9 | 1 | 2 | 2 | 0 | 0 | 8 | 6 |

在 C 的数组初始化语法里，方括号里可以放下标：`['y'] = '1'` 并不是“第 4 个元素”，而是把 ASCII 值 121 那个位置的字节设成字符 `'1'`（即数值 49）。没有写出的下标会被初始化为零。于是 [main.c](main.c) 可以只写九条指定初始化器，其余交给 256 个元素的默认零值：

```c
unsigned char NQqPQyqUth[256] = {
    ['b'] = '8', ['e'] = '6', ['g'] = '1', ['h'] = '0',
    ['i'] = '2', ['n'] = '0', ['u'] = '2', ['y'] = '1',
    ['z'] = '9',
};
```

这个定义会被编译成 `build/t03-symbol.o`。`nm` 对比时，`NQqPQyqUth` 从原文件的 `C` 变成补丁对象里的 `D`（已初始化的数据定义）。链接器解析同一个全局符号时，用这个有内容的定义取代原来的公共符号，于是 `phase3.o` 里 `0x34` 处的 `R_386_32` 就指向了这张表。这就是为什么额外新增的对象能影响“原函数”。

## 链接后看结果

```sh
make -B build/t03-symbol
./build/t03-symbol
```

输出：

```text
191220086
```

`make` 执行的是把 `materials/main.o`、`materials/phase3.o` 和新建的 `build/t03-symbol.o` 链接成 `build/t03-symbol`。原来的 `materials/phase3.o` 没有被改；改动只通过新增的同名数组完成。

[下一步：Phase 4](../t04-switch/README.md) · [更细的符号解析过程](../details/t03-symbol.md) · [实验目录](../README.md)
