# 2.3 lea 算出地址，mov 从地址取值

## 1. 先认清数组和寄存器

[原题 2.3](../实验二.pdf) 要求跟踪 `eax`、`ebx`、`ecx`。寄存器是处理器里暂存数据的位置。这里约定 `eax` 保存地址，`ebx` 保存读出的数，`ecx` 保存下标。它们的用途由指令决定。

[main.c](main.c) 定义 `uint32_t p[2] = {0x12345678u, 0x11223344u};`。两元素各占 4 字节。原题直接用 `ebp-0x14` 指向首元素，源码改为把数组地址交给编译器分配寄存器，避免依赖固定的栈位置。

## 2. 找到首地址

在 [Lab 2](../README.md) 目录执行（服务器 GCC 13.3.0，32 位，默认 `-O2`）：

```sh
make -B build/t03-mov-lea
./build/t03-mov-lea
objdump -Mintel --no-show-raw-insn --disassemble=main build/t03-mov-lea
```

```asm
804906f: lea edx,[ebp-0x14]
8049080: mov DWORD PTR [ebp-0x14],0x12345678
8049087: mov DWORD PTR [ebp-0x10],0x11223344
```

`ebp` 是这次函数栈帧的基准。第一条只算出 `&p[0]` 放进 `edx`，后两条才把初始化值分别写到两个相差 4 字节的位置。这里用 Intel 语法，目标在左，和源码内嵌汇编的 AT&T 顺序相反。

## 3. 跟踪两次读取

```asm
804908e: lea eax,[edx]
8049090: mov DWORD PTR [ebp-0x28],eax
8049093: mov ebx,DWORD PTR [eax]
8049095: mov DWORD PTR [ebp-0x20],ebx
8049098: mov ecx,0x1
804909d: lea eax,[eax+ecx*4]
80490a0: mov DWORD PTR [ebp-0x24],eax
80490a3: mov ebx,DWORD PTR [eax]
80490a5: mov DWORD PTR [ebp-0x1c],ebx
80490a8: mov DWORD PTR [ebp-0x18],ecx
```

按这次程序保存并打印的快照，五条核心指令依次是：

| 指令位置 | 等价的 C 含义 | 本步改变的寄存器 |
|---|---|---|
| 804908e | `&p[0]`，只求地址 | eax = `0xffa20ee4` |
| 8049093 | `p[0]`，从该地址读 4 字节 | ebx = `0x12345678` |
| 8049098 | `index = 1` | ecx = `1` |
| 804909d | `&p[index]`，旧 eax 加 `1 * 4` | eax = `0xffa20ee8` |
| 80490a3 | `p[index]`，使用新地址读取 | ebx = `0x11223344` |

其余五条 `mov` 的目标是内存，依次保存 `address0`、`value0`、`address1`、`value1`、`index`。这些快照让后面的 `printf` 能显示寄存器被复用前的值。`mov` 可以读、写或复制，只有源操作数是内存时才从内存取值。

## 4. 对照运行结果

```text
eax after lea p[0] = 0xffa20ee4
ebx after mov p[0] = 0x12345678
ecx index         = 0x00000001
eax after lea p[1] = 0xffa20ee8
ebx after mov p[1] = 0x11223344
p[0]: address=0xffa20ee4 value=0x12345678
p[1]: address=0xffa20ee8 value=0x11223344
```

下一次运行栈地址可能不同。核对时看两个地址相差 4、读出的数与初始化一致。程序的返回值只检查两个元素值，地址间距由输出核对。
