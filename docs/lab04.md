# lab04 实现说明

## 题目对应

本实验面对给定的 32 位 Linux `bomb` 程序 , 要求通过反汇编和调试分析阶段输入 . 工具文件是 [../labs/lab04/tools/solve_phases.py](../labs/lab04/tools/solve_phases.py) , 原始材料位于 [../labs/lab04/materials/](../labs/lab04/materials/) .

## 输入 -> 处理 -> 输出

- `phase0` 的字符串比较条件 -> 直接读取程序中的常量字符串 -> 输出完整文本 .
- `phase1` 的整数转双精度和两个 32 位比较 -> 计算双精度的低字和高字 -> 输出两个十进制整数 .
- `phase2` 的递推关系 -> 从初始值 `0x86` 逐项计算 -> 输出九个整数 .
- `phase3` 的跳转表条件 -> 选择最短的合法索引和值 -> 输出 `254 189` .

脚本把已经完成的分析结果固化为可重复检查的输出 . 它不能替代对 `bomb` 的 `objdump` , GDB 和控制流分析 ; 阅读时应同时查看原始二进制和实验 PDF .

## 运行

```sh
make
make check
cat build/phase0-3.txt
```

当前实现包含 `phase0` 至 `phase3` 的输入推导 , 其中课程 README 标出的 `phase2` 是选做阶段 . 其他阶段不在当前实现范围内 .
