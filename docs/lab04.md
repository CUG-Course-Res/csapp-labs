# lab04 实现说明

lab04 面对给定的 32 位 Linux `bomb` 程序 .
每个阶段的输入生成器都只负责一个 phase , 入口分别位于 `labs/lab04/tNN-*/solve.py` .

## t01-phase0-string

通过 `strcmp` 调用和 `.rodata` 内容确认完整字符串 .

```sh
cd labs/lab04
make build/t01-phase0.txt
cat build/t01-phase0.txt
objdump -s -j .rodata materials/bomb
objdump -d -Mintel materials/bomb
```

结果是 `A text line is a sequence of ASCII characters.` .

## t02-phase1-float

程序先把一个立即数转成双精度数 , 再比较该双精度数的低 32 位和高 32 位 .
`solve.py` 使用同样的 IEEE 754 位级拆分过程 .

```sh
make build/t02-phase1.txt
cat build/t02-phase1.txt
objdump -d -Mintel materials/bomb
```

结果是 `1107296256 1101196553` .

## t03-phase2-loop

从循环初值和更新指令恢复递推 :
下一项等于上一项减去 `2 * index - 1` .
因此九个数为 `134 133 130 125 118 109 98 85 70` .

```sh
make build/t03-phase2.txt
cat build/t03-phase2.txt
```

实验 PDF 把该阶段标为选做 .

## t04-phase3-switch

先确认输入范围检查 , 再读取跳转表对应的分支 .
当前材料中使用 `254 189` 作为合法索引和值 .

```sh
make build/t04-phase3.txt
cat build/t04-phase3.txt
```

## t05-phase4-arithmetic

逐条记录算术指令 , 寄存器变化和条件跳转 , 把它们转换成整数约束 .
当前材料的输入是 `1 13` .

```sh
make build/t05-phase4.txt
cat build/t05-phase4.txt
```

## t06-phase5-chain

跟踪第一个输入经过的链式计算 , 再确认第二个输入与累计结果的比较 .
当前材料的输入是 `0 48` .

```sh
make build/t06-phase5.txt
cat build/t06-phase5.txt
```

## t07-phase6-arguments

先确定七个输入对应的栈位置 , 再检查范围 , 重复值和最终顺序 .
当前材料的排列是 `5 6 2 7 3 4 1` .

```sh
make build/t07-phase6.txt
cat build/t07-phase6.txt
```

## 汇总检查

```sh
make check
make check-bomb
```

`make check` 分别检查七个阶段文件 .
`make check-bomb` 再把汇总输入交给提供的 `bomb` .
两者都不能替代 `objdump` , GDB 和控制流分析 .
