# 验证记录

## 环境

验证在 `zelong_sun_231` 对应的远端 Linux 环境中完成 .
该机器是 64 位 Ubuntu x86-64 , 但已安装 GCC multilib 和 32 位运行库 , 可以生成和运行 ELF32 程序 .

关键工具包括 :

- `gcc -m32`
- `gdb`
- `objdump`
- `readelf`
- 实验材料提供的 `bomb` , `bufbomb` , `hex2raw` 和 `makecookie`

## lab01

```sh
cd labs/lab01
make clean
make CC=gcc CFLAGS="-m32 -O2 -std=c11 -Wall -Wextra -Wpedantic"
make check
./build/t03-matrix-cache 16
```

逐题产物是 :

- `build/t01-xor-swap`
- `build/t02-float-error`
- `build/t03-matrix-cache`

## lab02

```sh
cd labs/lab02
make clean
make CC=gcc CFLAGS="-m32 -O2 -std=c11 -Wall -Wextra -Wpedantic"
make check
```

逐题产物是 :

- `build/t01-integer-output`
- `build/t02-float-conversion`
- `build/t03-mov-lea`
- `build/t04-bit-and`
- `build/t05-less-or-equal`

## lab03

```sh
cd labs/lab03
make clean
make CC=gcc CFLAGS="-m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic"
make check
```

`make check` 会分别运行 `t01-calls` , 普通 `bug` 输入和受控 `hack` .
返回地址偏移由当前实验构建中的栈布局确认 , 不能把其他环境的地址直接迁移过来 .

## lab04

```sh
cd labs/lab04
make clean
make
make check
make check-bomb
```

七个阶段分别生成 :

- `build/t01-phase0.txt`
- `build/t02-phase1.txt`
- `build/t03-phase2.txt`
- `build/t04-phase3.txt`
- `build/t05-phase4.txt`
- `build/t06-phase5.txt`
- `build/t07-phase6.txt`

`build/phase0-6.txt` 只是把七个独立结果按顺序汇总 , 供 `bomb` 一次读取 .

## lab05

```sh
cd labs/lab05
make clean
userid=20241003223
make USER_ID="$userid"
make check
make USER_ID="$userid" check-bufbomb
```

六个 payload 分别生成 :

- `build/t01-smoke.hex`
- `build/t02-fizz.hex`
- `build/t03-bang.hex`
- `build/t04-rumble.hex`
- `build/t05-boom.hex`
- `build/t06-kaboom.hex`

普通关卡逐个通过同一个用户号验证 , Nitro 关卡在每个 `bufbomb -n` 进程中连续输入五个 payload.

## lab06

```sh
cd labs/lab06
make clean
make STUDENT_ID=20241003223
make inspect
make check STUDENT_ID=20241003223
```

六个阶段均完成链接和运行 .
`phase5` 和 `phase6` 的输出受随附材料中的 9 字符字符串限制 , 与 PDF 写出的 10 字符目标存在版本差异 , 详见 `docs/lab06.md` .

## 判定边界

`make check` 只表示仓库中的可重复检查通过 .
读者仍应理解每个阶段的输入为什么成立 , 哪些地址和重定位类型依赖当前材料 , 以及哪些结论不能直接迁移到另一份目标二进制 .
