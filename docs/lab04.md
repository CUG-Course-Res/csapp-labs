# lab04 实现说明

## 题目对应

本实验面对给定的 32 位 Linux `bomb` 程序 , 要求通过反汇编和调试分析阶段输入 . 工具文件是 [../labs/lab04/tools/solve_phases.py](../labs/lab04/tools/solve_phases.py) , 原始材料位于 [../labs/lab04/materials/](../labs/lab04/materials/) .

## 阶段结果

| 阶段 | 推导方法 | 输入 |
| --- | --- | --- |
| `phase0` | 从字符串比较指令和只读数据中恢复完整文本 | `A text line is a sequence of ASCII characters.` |
| `phase1` | 把整数转换为双精度数 , 再读取低 32 位和高 32 位 | `1107296256 1101196553` |
| `phase2` | 根据循环中的递推关系逐项计算 | `134 133 130 125 118 109 98 85 70` |
| `phase3` | 根据跳转表和范围条件选取合法索引和值 | `254 189` |
| `phase4` | 根据比较分支恢复两个整数约束 | `1 13` |
| `phase5` | 根据输入范围和跳转关系恢复两个整数 | `0 48` |
| `phase6` | 根据多个栈参数和校验分支恢复七个整数 | `5 6 2 7 3 4 1` |

脚本把已经完成的分析结果固化为可重复检查的输出 . 它不能替代对 `bomb` 的 `objdump` , GDB 和控制流分析 ; 阅读时应同时查看原始二进制和实验 PDF .

## 运行

```sh
make
make check
make check-bomb
cat build/phase0-6.txt
```

`make check` 检查七行输入是否与当前二进制的推导结果一致 . `make check-bomb` 会把完整输入交给提供的 `bomb` 并确认所有阶段通过 . `materials/bomb` 是 32 位 Linux 程序 , 最终验证应在远端 Linux 环境中执行 .

## 阅读入口

- [../labs/lab04/](../labs/lab04/) : 本实验目录的运行入口 .
- [../labs/lab04/tools/solve_phases.py](../labs/lab04/tools/solve_phases.py) : 阶段输入生成脚本 .
- [../labs/lab04/实验四.pdf](../labs/lab04/实验四.pdf) : 本班实验范围和原始要求 .
