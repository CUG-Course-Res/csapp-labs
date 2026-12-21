# 实验六 程序的链接

本实验通过修改和链接可重定位目标文件 , 观察符号解析 , 重定位和 ELF 文件结构 .
每个阶段单独放在一个 `tNN-` 目录中 . 阅读时一次只处理一个阶段 .

## 环境

下面的命令在实验目录中执行 :

```sh
cd labs/lab06
```

本实验必须使用能够运行 32 位 ELF 的 Linux 环境 . SSH 231 上的构建命令是 :

```sh
make clean
make CC=gcc CFLAGS="-m32 -O2 -std=c11 -Wall -Wextra -Wpedantic" STUDENT_ID=20241003223
```

`materials/*.o` 是题目提供的原始目标文件 . 程序只把修改后的副本写入 `build/` , 不会原地修改 `materials/` .

## t01-data

### 题目

修改 `phase1.o` 的 `.data` 节 , 把题目要求的字符串替换成自己的学号 .

### 思路

`phase1.o` 的函数已经会调用 `puts` . 需要做的只是找到 `.data` 中函数引用的字符串位置 , 把该区域替换为学号并保留结尾的 `\0` .

### 运行

```sh
make build/t01-data STUDENT_ID=20241003223
./build/t01-data
```

应输出 :

```text
20241003223
```

如果要检查补丁只改了数据节 :

```sh
readelf -S materials/phase1.o
objdump -s build/t01-data.o
```

### 完成标准

程序输出自己的学号 , 原始 `materials/phase1.o` 没有被修改 .

## t02-text

### 题目

修改 `phase2.o` 的 `.text` 节 , 让程序输出自己的学号 .

### 思路

`.text` 中的 `do_phase` 原本是一段空出的 NOP 区域 . 补丁程序在这段空间中写入函数序言 , 学号字符串和跳转指令 , 再复用目标文件中已有的 `puts` 调用 .

### 运行

```sh
make build/t02-text STUDENT_ID=20241003223
./build/t02-text
```

应输出 :

```text
20241003223
```

对照反汇编 :

```sh
objdump -dr -Mintel materials/phase2.o
objdump -dr -Mintel build/t02-text.o
```

### 完成标准

链接后的程序输出自己的学号 , 并且补丁只写入 `build/t02-text.o` .

## t03-symbol

### 题目

通过符号解析补齐 `phase3.o` 缺少的数组符号 .

### 思路

`phase3.o` 的代码把输入字符串中的字符作为下标 , 访问名为 `NQqPQyqUth` 的数组 . `t03-symbol/main.c` 定义这个数组 , 只在题目使用到的字符位置填写目标数字 .

### 运行

```sh
make build/t03-symbol
./build/t03-symbol
```

应输出 :

```text
191220086
```

查看未定义符号和补丁对象 :

```sh
readelf -s materials/phase3.o
readelf -s build/t03-symbol.o
```

### 完成标准

链接器能够解析 `NQqPQyqUth` , 程序输出 `191220086` .

## t04-switch

### 题目

修改 `phase4.o` 的 `.rodata` 跳转表 , 使 cookie `SNXGJTCFP` 经过 switch 分支后得到目标字符串 `191220086` .

### 思路

程序先把 cookie 中的字母转换为跳转表下标 , 再跳到不同的代码分支写入数字 . 补丁只重写与 cookie 字符相关的表项 , 不修改原始 `.text` .

### 运行

```sh
make build/t04-switch
./build/t04-switch
```

应输出 :

```text
191220086
```

查看跳转表所在的节 :

```sh
readelf -S materials/phase4.o
objdump -s build/t04-switch.o
```

### 完成标准

程序输出 `191220086` , 并且修改对象文件中的 `.rodata` 表项能够正常链接 .

## t05-relocation

### 题目

恢复 `phase5.o` 的 `.rel.text` 中被清零的 7 条重定位记录 .

### 思路

每条 ELF32 `REL` 记录包含偏移和符号信息 . 补丁按照反汇编中出现的地址和符号 , 分别恢复 `R_386_32` 与 `R_386_PC32` .

### 运行

```sh
make build/t05-relocation
./build/t05-relocation
```

当前随附目标文件的实际输出是 :

```text
UuUHH[[!?
```

检查重定位记录 :

```sh
readelf -r materials/phase5.o
readelf -r build/t05-relocation.o
```

### 完成标准

7 条空重定位记录被恢复 , 链接后的程序能够运行到结束 .

## t06-pic

### 题目

恢复 `phase6.o` 的 PIC 重定位记录和两个 `get_pc_thunk` 函数 .

### 思路

本题需要恢复 8 条 `R_386_GOTPC` 或 `R_386_GOT32X` 记录 . 两个 thunk 原本被替换为无效内容 , 需要分别恢复为从栈顶取出返回地址到 `eax` 或 `ebx` , 然后返回 .

### 运行

```sh
make build/t06-pic
./build/t06-pic
```

当前随附目标文件的实际输出是 :

```text
a*aTTgg-K
```

检查 PIC 重定位和 thunk :

```sh
readelf -r materials/phase6.o
readelf -r build/t06-pic.o
objdump -dr -Mintel build/t06-pic.o
```

### 完成标准

8 条 PIC 重定位记录和两个 thunk 都被恢复 , 链接后的程序能够运行到结束 .

## 材料版本说明

实验 PDF 把 phase5/6 的目标字符串写成 `?K?b[Sl?Q@` , 共 10 个字符 . 当前随附的 `phase5.o` 和 `phase6.o` 中实际嵌入的是 9 个字符的 `191220086` . 由于程序使用 `strlen` , 当前材料只能产生上面记录的 9 字符输出 . 这里不篡改题目要求保持不变的数据节来强行匹配 PDF.

## 整体检查

完成逐阶段阅读后 , 再使用下面的命令一次性回归 :

```sh
make inspect
make check
```

`make inspect` 只打印原始 ELF32 文件的节表 . `make check` 只做汇总检查 , 不替代上面的逐题步骤 .

## 阅读入口

- [../../docs/lab06.md](../../docs/lab06.md) : 更详细的逐阶段解释 .
- [./实验六.pdf](./实验六.pdf) : 原始实验要求 .
