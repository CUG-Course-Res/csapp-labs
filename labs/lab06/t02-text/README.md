# Phase 2（2.2 必做）　只改代码节，字符串地址从哪里来？

[课程原题](../实验六.pdf) · [附件要求](../materials/题目_链接与ELF.pdf) · [patch.py](patch.py)

题目 2.2 只允许改 `materials/phase2.o` 的 `.text` 节，再与 `materials/main.o` 链接，程序仍然只输出学号 `20241003223`。上一题可以改 `.data` 里的字符串；这一次 `.data` 不能动，学号本身也得放进代码节。先看 `.text` 里原本有哪些东西，以及哪段代码已经会调用 `puts`。

## `.text` 住着哪几个函数

```sh
readelf -SW materials/phase2.o | grep ' .text '
nm -n materials/phase2.o
```

```text
  [ 1] .text    PROGBITS    00000000 000034 0000d7 00  AX  0   0  1
```

和 phase 1 的 `.data` 相比，这一节的标志是 `AX`（`A`：装载时要分配空间；`X`：可以当指令执行）。`Off = 0x34`、`Size = 0xd7` 表示它占文件 52 到 266 这 215 个字节；整个目标文件是 1508 字节。

`nm -n` 按地址列出符号：`kfSvKnbh` 在节内 `0x61`（小写 `t`：本文件的函数），`do_phase` 在 `0x91`（大写 `T`：别的模块也能引用）。`main.o` 通过全局的 `phase` 指针调用 `do_phase`；它就是我们能改的入口。原版的 `do_phase` 是：

```asm
00000091 <do_phase>:
  91: 55        push   %ebp
  92: 89 e5     mov    %esp,%ebp
  94: 90        nop
  ...
  d4: 90        nop
  d5: 5d        pop    %ebp
  d6: c3        ret
```

从 `0x94` 到 `0xd4` 全是 `90`（NOP，无操作）。所以它现在什么也没做就返回 0；改代码节的任务，就是在这片空位里放入一段真正会输出学号的指令。

## 已有的 `puts` 调用想要什么参数

再对同一文件运行 `objdump -M att -dr materials/phase2.o`，看 `kfSvKnbh` 里靠后的这一段：

```asm
 7e: 83 ec 0c              sub    $0xc,%esp
 81: ff 75 0c              push   0xc(%ebp)
 84: e8 fc ff ff ff        call   ...
                             85: R_386_PC32 puts
 89: 83 c4 10              add    $0x10,%esp
 8c: eb 01                 jmp    8f
 8e: 90                    nop
 8f: c9                    leave
 90: c3                    ret
```

这里不用管 `0x7e` 之前的分支，只看它被走到时做了什么。`push 0xc(%ebp)` 把“当前帧指针上方 12 字节处的内容”压栈。函数参数按约定放在 `0x8(%ebp)`、`0xc(%ebp)`；所以这里交给 `puts` 的正是**第二个参数**，它被当作 `char *` 指向的字符串首地址。`call puts` 下面的 `R_386_PC32` 让链接器算出调用 `puts` 的相对位移；`add $0x10,%esp` 清掉传参用的栈，后面的 `leave; ret` 恢复调用者的帧。

于是有一个省事的目标：**让 `do_phase` 把学号的地址写到某个帧的 `0xc(%ebp)`，再跳到 `0x7e`**。那里已经替我们写好了 `push`、`call puts` 和收尾，不需要重新发明输出函数。

## 先造一个让 `0xc(%ebp)` 生效的新帧

如果直接停在 `do_phase` 原来的帧里，`0xc(%ebp)` 是调用者栈上的位置，不能乱写。所以先在栈上复制一个小帧，让 `%ebp` 指向它：

```asm
 91: 55                    push   %ebp
 92: 89 e5                 mov    %esp,%ebp
 94: e8 00 00 00 00        call   99 <do_phase+0x8>
 99: 58                    pop    %eax
 9a: 05 20 00 00 00        add    $0x20,%eax
 9f: 8b 55 00              mov    0x0(%ebp),%edx
 a2: 8b 4d 04              mov    0x4(%ebp),%ecx
 a5: 83 ec 10              sub    $0x10,%esp
 a8: 89 14 24              mov    %edx,(%esp)
 ab: 89 4c 24 04           mov    %ecx,0x4(%esp)
 af: 89 e5                 mov    %esp,%ebp
 b1: 89 45 0c              mov    %eax,0xc(%ebp)
 b4: e9 c5 ff ff ff        jmp    7e <kfSvKnbh+0x1d>
 b9: 32 30 32 34 31 ...    # 学号的 ASCII 字节，不是指令
```

逐段看：

- `push %ebp; mov %esp,%ebp` 是普通函数序言。此后 `(%ebp)` 存着 caller 的旧 `%ebp`，`0x4(%ebp)` 是 `call do_phase` 留下的返回地址；它们随后要原样还给 `main`。
- `call 99` 的十六进制是 `e8 00 00 00 00`：它先压入下一条指令地址 `0x99`，再跳到 `0x99`。`pop %eax` 正好把这个地址弹出到 `%eax`。这是一条取得“当前运行位置”的常用办法，不依赖链接后的绝对地址。
- 从 `0x99` 到学号首字节 `0xb9` 的距离是 `0x20`，所以 `add $0x20,%eax` 后 `%eax = 0xb9`。学号就紧接在跳转指令后。
- `mov 0x0(%ebp),%edx`、`mov 0x4(%ebp),%ecx` 把旧帧指针和返回地址存起来。`sub $0x10,%esp` 在栈上腾出 16 字节，`mov %edx,(%esp)`、`mov %ecx,0x4(%esp)` 把它们放进新区域的头两个槽。`mov %esp,%ebp` 以后，这块区域就是新的帧。
- `mov %eax,0xc(%ebp)` 把 `0xb9` 写进新帧的“第二参数”位置。然后 `jmp 0x7e` 跳进已有的 `puts` 路径。

跳转指令的位移是相对**下一条指令**的：这条 `jmp` 位于 `0xb4`，长 5 字节，下一条在 `0xb9`，所以位移为 `0x7e - 0xb9 = -0x3b`，按小端写进指令就是 `c5 ff ff ff`。程序到 `0x7e` 时，`push 0xc(%ebp)` 读到的就是 `0xb9` 的学号指针；`puts` 打印完，`leave; ret` 会从复制的新帧里弹出旧 `%ebp` 和原来的返回地址，回到 `main`，就像 `do_phase` 正常返回一样。

## 把学号字节放到 `0xb9`

`0xb9` 开始的字节是学号 ASCII 的后接零：

```text
32 30 32 34 31 30 30 33 32 32 33 00
```

即 `20241003223\0`。最后一个零是 C 字符串的结束标记。字串一直延伸到 `0xc5` 前；脚本把后面的空位仍用 `0x90` 填满，到 `0xd5` 之前都不越过原 `do_phase` 的 `pop %ebp; ret`。`0xd5` 的收尾现在不会被走到（成功路径先在 `0x7e` 的 `leave; ret` 里回去了），保留它不影响代码节长度。

上面这段代码就是 [patch.py](patch.py) 按字节写进去的内容：`start = 0x91`，`jump_offset = start + len(code)`，用 `0x7e - (jump_offset + 5)` 算跳转位移；`string_offset = start + len(code)` 得 `0xb9`，再用 `<i` 把 `string_offset - (start + 8)`（即 `0x20`）补到 `add` 指令的四字节字段里。`start` 后面的旧 NOP 被新代码替换，多出来的空间继续是 NOP；它不增加 `.text` 的 0xd7 字节。

## 用原程序验收，并确认没改别的节

```sh
make -B build/t02-text
./build/t02-text
```

链接后只打印：

```text
20241003223
```

再比较链接前的两个目标文件：

```sh
wc -c materials/phase2.o build/t02-text.o
cmp -l materials/phase2.o build/t02-text.o | sed -n '1p;$p'
cmp -l materials/phase2.o build/t02-text.o | wc -l
```

两份都是 1508 字节。`cmp -l` 一共 49 条差异，首末是 `201 220 350` 和 `249 220 0`；减一换成从 0 开始的偏移就是 200 到 248，正好落在 `.text` 的 52–266 内。其他节没有被脚本碰过。

[下一步：Phase 3](../t03-symbol/README.md) · [更细的代码构造过程](../details/t02-text.md) · [实验目录](../README.md)
