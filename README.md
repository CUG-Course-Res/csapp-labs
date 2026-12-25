# CSAPP 课程设计

中国地质大学（武汉）计算机系统基础课程的六个实验。从 C 程序的数值与访存行为出发，逐步分析 IA-32 指令、过程调用和 ELF 链接。每题的要求、源码、独立构建命令和完成标准见下表第一列。

| 实验 | 核心问题 | 延伸阅读 |
| --- | --- | --- |
| [01 开发环境和编程实践](labs/lab01/README.md) | 交换、累加顺序和缓存如何影响结果？ | [误差与步长](docs/lab01.md) |
| [02 数据的存储与运算](labs/lab02/README.md) | 位模式、数值转换和地址有什么区别？ | [表示与边界](docs/lab02.md) |
| [03 程序的机器级表示](labs/lab03/README.md) | 参数和局部变量在调用中如何变化？ | [栈帧](docs/lab03.md) |
| [04 二进制程序逆向工程](labs/lab04/README.md) | 如何还原七个阶段的输入约束？ | [数据流](docs/lab04.md) |
| [05 缓冲区溢出攻击](labs/lab05/README.md) | 六个关卡分别检查哪种程序状态？ | [验证边界](docs/lab05.md) |
| [06 程序的链接](labs/lab06/README.md) | 链接器怎样解析符号和填入地址？ | [ELF 与材料版本冲突](docs/lab06.md) |

## 环境与首次构建

在指定 SSH 环境的仓库根目录执行实验命令。主机为 Ubuntu x86-64，目标为小端 IA-32 Linux ELF。需要 GNU Make、GCC multilib、32 位 libc 开发包和运行库、Python 3（验证版本 3.12）、binutils 和 GDB。macOS 只用于阅读、编辑与报告整理。涉及越界的示例仅限课程隔离环境。

```sh
make -C labs/lab01 clean
make -C labs/lab01 check
```

`check` 自动构建前置目标。单题与整组使用同一 Makefile；切换编译器或编译选项后先清理对应实验。完整流程见[验证记录](docs/verification.md)。实验六最后两题按附件实际输出核验，不能据此宣称匹配 PDF。

## 文件归属

- [labs/](labs/)：每个实验的 PDF、README 和 Makefile 放在实验目录。每个 `tNN-*` 是一题，`tools/` 存放共享模块。保留 `materials/` 中无法从本仓库重建的程序和目标文件，勿原地修改。
- `build/`：各实验独立生成的可执行文件、调试信息、文本输入和对象副本，不入 Git。`make clean` 删除当前实验的整个构建目录。
- [docs/](docs/)：原理分析和验证证据；[templates/](templates/)：空白报告模板。个人报告及资源仅保留在本地 `docs/reports/`，不发布。
