# 验证记录

## 环境

验证在 `zelong_sun_231` 对应的远端 Linux 环境中完成 . 该机器是 64 位 Ubuntu x86-64 , 但已安装 GCC multilib 和 32 位运行库 , 可以生成和运行 ELF32 程序 .

关键工具包括 :

- `gcc -m32`
- `gdb`
- `objdump`
- `readelf`
- 实验材料提供的 `bomb` , `bufbomb` , `hex2raw` 和 `makecookie`

## 验证命令

lab01 至 lab03 :

```sh
cd labs/lab01
make clean
make CC=gcc CFLAGS="-m32 -O2 -std=c11 -Wall -Wextra -Wpedantic"
./build/swap
./build/float_error
./build/matrix 16

cd ../lab02
make clean
make CC=gcc CFLAGS="-m32 -O2 -std=c11 -Wall -Wextra -Wpedantic"
./build/data_repr
./build/bit_ops

cd ../lab03
make clean
make CC=gcc CFLAGS="-m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic"
hacker=$(nm -n build/bug | awk '$3 == "hacker" {print "0x" $1; exit}")
./build/hack "$hacker"
```

lab04 :

```sh
cd labs/lab04
make clean
make
make check
make check-bomb
```

lab05 :

```sh
cd labs/lab05
make clean
make
make check
make check-bufbomb USER_ID=20241003223
```

Nitro 的检查会在每个 `bufbomb -n` 进程中连续输入五个 `kaboom` payload , 共运行五个进程 . 五次运行均得到 `VALID` 和 `NICE JOB!` .

lab06 :

```sh
cd labs/lab06
make clean
make STUDENT_ID=20241003223
make inspect
make check STUDENT_ID=20241003223
```

## 结果

- lab01 : `swap` , `float_error` 和小规模 `matrix` 运行成功 .
- lab02 : 数据表示和位运算边界样例运行成功 .
- lab03 : 32 位 GDB 检查确认 `buffer` 到保存返回地址的偏移为 28 字节 , `hack` 已实际跳转到 `hacker` .
- lab04 : `phase0` 至 `phase6` 全部通过提供的 `bomb` .
- lab05 : 六个关卡的 payload 均通过提供的 `bufbomb` , Nitro 连续输入验证也通过 .
- lab06 : 六个阶段均完成链接和运行 . phase5/6 的重定位和 PIC 修复完整 , 但程序输出受随附 9 字符材料限制 , 与 PDF 写出的 10 字符目标不一致 .

## 判定边界

`make check` 只表示仓库中的可重复检查通过 . 读者仍应理解每个阶段的输入为什么成立 , 哪些地址和重定位类型依赖当前材料 , 以及哪些结论不能直接迁移到另一份目标二进制 .
