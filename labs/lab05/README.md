# 实验五　缓冲区溢出攻击

[课程原题](实验五.pdf) · [题目说明](materials/题目_缓冲区溢出攻击.pdf) · [原始程序](materials/bufbomb)

课程页要求 2.1 smoke、2.2 fizz 两关；bang、rumble、boom、kaboom 是扩展。不论做哪关，出发点都是同一个事实：`getbuf` 用没有长度限制的 `Gets` 往一个局部数组里写输入。

## 第 0 步：这个实验在做什么


`bufbomb` 是一个已经编译好的程序。它运行时先打印 `Userid:` 和 `Cookie:`，然后调用 `getbuf()` 从标准输入读一行。题面给出了 `getbuf` 的 C 伪代码：

```c
int getbuf()
{
    char buf[NORMAL_BUFFER_SIZE];
    Gets(buf);
    return 1;
}
```

`Gets` 和标准库的 `gets` 类似：它不停地读，直到换行或输入结束，把读到的字节都写进 `buf`，最后补一个结束零；**它不知道 `buf` 有多大，也不知道要把多少字节传进来**。所以输入短的时候能正常返回 1；输入一长，就会从数组的末尾写到相邻的栈数据上。

在栈帧里，`buf` 的上面依次是保存的 `%ebp` 和返回地址。`getbuf` 结束时执行 `leave; ret`：`leave` 恢复旧栈帧，`ret` 把返回地址弹进 `%eip`。如果我们的输入把那个返回地址盖掉了，`ret` 就会去我们写的地址，而不是回到原来的调用者。六关的不同要求，就是“要让 `ret` 去哪里、要带什么参数、要不要正常回到调用者”的不同。

每次做对没有，程序会自己说：成功时经过对应函数的 `validate(...)`，最后出现 `VALID` 和 `NICE JOB!`。失败分支最后也会调用 `exit(0)`，所以**只看退出状态分不出来**，要看屏幕上打印的是哪个 `...!` 消息，以及有没有 `VALID`。

本次示例使用的 userid 是仓库默认的当前学号 `20241003223`，`makecookie` 给出的 cookie 是 `0x6a64d17e`。换一个 `-u` 会改 cookie；后面构造 fizz、bang 等关的输入要用到它。

## 第一关要确认的距离

先反汇编 `getbuf`：

```sh
objdump -M att --no-show-raw-insn --disassemble=getbuf materials/bufbomb
```

它的 `lea -0x67(%ebp),%eax` 给出缓冲区起点，`Gets` 就从这个地址开始写。返回地址在 `%ebp+4`，所以从缓冲区开头到返回地址是 `0x67 + 4 = 0x6b = 107` 字节。也就是说，输入的前 107 个字节用来填满数组、保存的 `%ebp`，**第 108 个字节起就是返回地址**（按从 1 开始数）。smoke 要做的，就是把这四个字节换成 `smoke` 的入口；fizz 还要在返回地址后面放它需要的参数。

输入里有地址等不可打印字节，所以用十六进制文本写、再用 `materials/hex2raw` 转成真正的字节：

```sh
materials/hex2raw < build/t01-smoke.hex > /tmp/lab05-smoke.raw
./materials/bufbomb -u 20241003223 < /tmp/lab05-smoke.raw
```

看到 `Smoke!: You called smoke()`、`VALID` 和 `NICE JOB!` 就表示这关通过。其余关卡都沿着同一件事展开，只是每次要在栈上多安排一些东西：

1. [smoke（必做）：只改返回地址，让 getbuf 去执行 smoke](t01-smoke/README.md)
2. [fizz（必做）：再让 fizz 的整数参数等于 cookie](t02-fizz/README.md)
3. [bang（扩展）：在栈上放入机器码，写 global_value 再跳到 bang](t03-bang/README.md)
4. [rumble（扩展）：在栈上准备字符串参数，让 eval2equal 认出 cookie 的文本](t04-rumble/README.md)
5. [boom（扩展）：恢复调用者的帧和返回位置，把 cookie 当作 getbuf 的返回值](t05-boom/README.md)
6. [kaboom（扩展）：在每次栈地址都不同的 Nitro 模式里连续通过五轮](t06-kaboom/README.md)

`make_payload.py` 是把已经算好的字节写进文件用的；每次先看 `getbuf` 的栈布局和要调用的函数的汇编，把偏移、地址和参数推出来，再用它把字节固定下来。每篇末尾的“补充说明”还会单独算一个小数字，帮助核对同一关的关键位置。
