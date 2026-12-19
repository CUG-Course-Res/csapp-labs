# 实验四 二进制程序逆向工程

本实验通过分析给定的 32 位 Linux 二进制程序 , 理解机器级代码和数据的含义 , 并练习反汇编和调试工具的使用 .

## 实验内容

1. 分析字符串比较阶段 `phase0` .
2. 分析浮点数表示阶段 `phase1` .
3. 分析循环阶段 `phase2` .
4. 分析跳转表阶段 `phase3` .
5. 分析算术约束阶段 `phase4` .
6. 分析链式计算阶段 `phase5` .
7. 分析多参数阶段 `phase6` .
8. 实际分析时以本目录提供的程序和实验文档为准 , 不直接套用课程视频中的程序结论 .

## 实现文件

- [./Makefile](./Makefile) : 生成阶段输入并执行静态检查 .
- [./tools/solve_phases.py](./tools/solve_phases.py) : 根据给定二进制程序的分析结果生成 `phase0` 至 `phase6` 的输入 .
- [./materials/](./materials/) : 原始二进制程序 , 源文件和实验说明 .

## 运行

```sh
make
make check
make check-bomb
cat build/phase0-6.txt
```

`make check` 检查七行输入是否与当前二进制的推导结果一致 . `make check-bomb` 会把完整输入交给提供的 `bomb` 并确认所有阶段通过 . 脚本输出的是当前 `materials/bomb` 对应的阶段输入 , 不能替代使用 `objdump` 和 GDB 对程序的逆向过程 .

## 阅读入口

- [../../docs/lab04.md](../../docs/lab04.md) : 说明每个阶段的推导关系 .
- [./实验四.pdf](./实验四.pdf) : 本班实验范围和原始要求 .
