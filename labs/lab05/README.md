# 实验五 缓冲区溢出攻击

本实验在课程提供的受控 32 位 Linux 程序中观察函数调用，栈帧和缓冲区越界之间的关系。
每个关卡都有自己的 `tNN-` 目录和 payload 生成脚本。
所有输入只针对本目录中的 `bufbomb`，不应迁移到其他程序或其他机器。

## 环境

从仓库根目录进入实验目录，后续命令均在此执行。整组构建可跳过，单题目标会自行建立输出目录。见 [Makefile](Makefile)。使用 Python 3 和课程原有工具，生成物不入库。

```sh
cd labs/lab05
userid=20241003223
```

最终验证使用 SSH 服务器上的 32 位 Linux 程序：

```sh
make clean
make USER_ID="$userid"
```

Makefile 会在 Linux 环境中调用 `materials/makecookie` 为 `USER_ID` 计算 cookie。
也可以显式传入已经计算好的值：

```sh
make clean
make USER_ID="$userid" COOKIE="$(./materials/makecookie "$userid")"
```

macOS 只用于阅读脚本，但不能替代 32 位 Linux 上的真实运行。
栈地址和返回地址必须以当前材料和当前环境中的 GDB 结果为准。

### 讲解前先区分三类证据

cookie 是课程程序按用户号生成的校验值。payload 是供课程程序读取的实验输入。生成文件只说明脚本有输出；静态检查只确认文件非空且含指定字节串；目标程序报告 `VALID` 才是该次运行的判据。[验证记录](../../docs/verification.md)中的关卡结果来自此前实验，引用时请标明是历史结果。

本班 PDF 要求前两关。演示时先对比它们的判据，再按需选讲后四关。最后回到防护：容量检查限制写入范围，栈保护帮助检测破坏，不可执行栈限制数据被当作指令执行。三者作用不同，不能替代源头的长度检查。

## t01-smoke · 控制流

### 题目

观察 `getbuf` 返回时控制流进入 `smoke`，而不是回到原来的调用位置。
这是实验 PDF 中的课程要求。

### 实现

源码：[t01-smoke/make_payload.py](t01-smoke/make_payload.py)。
脚本使用 107 字节填充，再写入 `smoke` 的小端地址。

### 独立构建与运行

```sh
make build/t01-smoke.hex USER_ID="$userid"
./materials/hex2raw < build/t01-smoke.hex | ./materials/bufbomb -u "$userid"
```

目标程序应报告 `VALID`。

### 现场演示

先说正常情况下函数结束后应回到调用者，再说明本关观察到不同的执行路径。历史判据是进入指定函数并被课程程序认可；只有程序退出或崩溃不能算成功。

### 完成标准

能够说明 107 字节偏移，小端地址和 `ret` 之间的关系，并在提供的 `bufbomb` 上得到 `VALID`。

## t02-fizz · 整数参数

### 题目

跳转到 `fizz`，并把 cookie 作为函数参数放到正确的栈位置。
这是实验 PDF 中的课程要求。

### 实现

源码：[t02-fizz/make_payload.py](t02-fizz/make_payload.py)。
payload 依次放置填充，`fizz` 地址，占位栈槽和 cookie 参数。

### 独立构建与运行

```sh
make build/t02-fizz.hex USER_ID="$userid"
./materials/hex2raw < build/t02-fizz.hex | ./materials/bufbomb -u "$userid"
```

### 现场演示

与上一关比较：即使控制流到达指定函数，函数仍会比较参数与本次用户标识对应的 cookie。讲清调用是否发生和实参是否正确是两个不同的问题。

### 完成标准

目标程序报告 `VALID`，并且能够解释返回地址，占位栈槽和 cookie 参数的排列顺序。

## t03-bang · 全局对象

### 题目

把 cookie 写入 `global_value`，再跳转到 `bang`。
本题是基于当前材料整理的扩展关卡。

### 实现

源码：[t03-bang/make_payload.py](t03-bang/make_payload.py)。
payload 中的短指令序列把 cookie 写入题目给定的全局变量，再通过 `ret` 进入 `bang`。

### 独立构建与运行

```sh
make build/t03-bang.hex USER_ID="$userid"
./materials/hex2raw < build/t03-bang.hex | ./materials/bufbomb -u "$userid"
```

### 现场演示

解释局部参数和全局变量的区别。前者属于一次调用，后者在进程内有独立存储位置。该题检查的是全局对象中的值，不能用打印出的参数值代替。

### 完成标准

目标程序报告 `VALID`，并且能够解释写入全局变量的指令，目标地址和返回控制流的顺序。

## t04-rumble · 字符串表示

### 题目

把 cookie 转换成十六进制字符串，放到栈中并调用 `rumble`。
本题是基于当前材料整理的扩展关卡。

### 实现

源码：[t04-rumble/make_payload.py](t04-rumble/make_payload.py)。
payload 把 ASCII 字符串放在自己的字节序列中，再把这个字符串地址放到参数位置。

### 独立构建与运行

```sh
make build/t04-rumble.hex USER_ID="$userid"
./materials/hex2raw < build/t04-rumble.hex | ./materials/bufbomb -u "$userid"
```

### 现场演示

用十进制 42 举例：整数 42 与文本 `2A` 表示同一个数，但文本由两个字符及结束符组成。函数接收字符串指针时，比较的是所指内容而非指针的数值。

### 完成标准

目标程序报告 `VALID`，并且能够区分整数形式的 cookie 和 ASCII 十六进制字符串形式的 cookie。

## t05-boom · 调用者状态

### 题目

调整保存的 EBP，写入 cookie，再返回到 `test`。
本题是基于当前材料整理的扩展关卡。

### 实现

源码：[t05-boom/make_payload.py](t05-boom/make_payload.py)。
payload 在覆盖返回地址之前保留保存的 EBP 位置，再写入调用者 EBP 和 `test` 的返回地址。

### 独立构建与运行

```sh
make build/t05-boom.hex USER_ID="$userid"
./materials/hex2raw < build/t05-boom.hex | ./materials/bufbomb -u "$userid"
```

### 现场演示

与前几关对照：返回值正确只是条件之一，调用者还必须能继续使用自己的局部变量。若程序中途崩溃或报告栈损坏，就不能把一次正确打印解释为完整通过。

### 完成标准

目标程序报告 `VALID`，并且能够说明为什么本题需要同时考虑保存的 EBP 和返回地址。

## t06-kaboom · 进程内连续验证

### 题目

在 Nitro 模式下连续完成五次 `kaboom`。
本题是基于当前材料整理的扩展关卡。

### 实现

源码：[t06-kaboom/make_payload.py](t06-kaboom/make_payload.py)。
Nitro 模式会改变栈的位置，因此 payload 使用 NOP sled 提高落入有效指令区域的概率，并在代码中修正 EBP 后调用 `testn`。

### 独立构建与运行

五个 payload 必须连续送入同一个 `bufbomb -n` 进程：

```sh
make build/t06-kaboom.hex USER_ID="$userid"
for run in 1 2 3 4 5; do
    for payload in 1 2 3 4 5; do
        ./materials/hex2raw < build/t06-kaboom.hex
    done | ./materials/bufbomb -u "$userid" -n
done
```

每次运行都应报告 `VALID`。
不能把五个 payload 分别交给五个独立进程，因为那样不是 Nitro 实验要求的运行方式。

### 现场演示

区分进程和输入次数。进程有独立的运行状态，新起一个进程就重新计数。历史记录的判据是单个进程内完成连续检查，不是把不同进程的零散成功消息相加。

### 完成标准

同一个 `bufbomb -n` 进程连续接受五次输入并全部通过，并能解释 NOP sled，保存的 EBP 和 `testn` 栈帧之间的关系。

## 整体检查

完成逐关阅读后，先检查每个 payload：

```sh
make check USER_ID="$userid"
```

如果 cookie 和目标程序材料匹配，再进行完整验证：

```sh
make USER_ID="$userid" check-bufbomb
```

`make check` 仅检查文件非空和指定字节串存在。
`make check-bufbomb` 才会在提供的 32 位 `bufbomb` 上实际运行关卡。

## 阅读入口

- [附加题目说明](materials/题目_缓冲区溢出攻击.pdf)

- [../../docs/lab05.md](../../docs/lab05.md)：关卡判据与验证边界。
- [./实验五.pdf](./实验五.pdf)：原始实验要求。
