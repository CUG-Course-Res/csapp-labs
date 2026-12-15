# 实验四 二进制程序逆向工程

本实验通过分析给定的 32 位 Linux 二进制程序 , 理解机器级代码和数据的含义 , 并练习反汇编和调试工具的使用 .

## 实验内容

1. 分析字符串比较阶段 `phase0` .
2. 分析浮点数表示阶段 `phase1` .
3. 分析循环阶段 `phase2` , 该部分为选做内容 .
4. 实际分析时以本目录提供的程序和实验文档为准 , 不直接套用课程视频中的程序结论 .

## 实现文件

- [./Makefile](./Makefile) : 生成阶段输入并执行静态检查 .
- [./tools/solve_phases.py](./tools/solve_phases.py) : 根据给定二进制程序的分析结果生成 `phase0` 至 `phase3` 的输入 .
- [./materials/](./materials/) : 原始二进制程序 , 源文件和实验说明 .

## 运行

```sh
make
make check
cat build/phase0-3.txt
```

脚本输出的是当前 `materials/bomb` 对应的阶段输入 . 它用于保存可重复的分析结果和检查工具 , 不能替代使用 `objdump` 和 GDB 对程序的逆向过程 .

## 阅读入口

- [../../docs/lab04.md](../../docs/lab04.md) : 说明每个阶段的推导关系 .
- [./实验四.pdf](./实验四.pdf) : 本班实验范围和原始要求 .
