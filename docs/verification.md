# 实验验证记录

## Lab 3.2 复核（2026-12-26）

在 SSH 仓库中按 `labs/lab03/Makefile` 重新构建这次记录的 `bug.c` 和 `hack.c`（GCC 13.3.0、GDB 15.0.50），验证对象位于 `build/t02-stack-and-control-flow/`。结果为：

- `./bug` 接收 15 个字符时正常回显并退出 0；接收 16 个字符时也退出 0，但连同结束标记已经写了 17 字节；接收 32 个 `A` 时 shell 的 `$?` 为 139（128 + 11），进程被 SIGSEGV 终止。
- 用 GDB 在 `strcpy` 前测得 `&buffer = 0xffffddd0`、`$ebp = 0xffffdde8`，返回地址槽与数组起点相差 `0x1c`（28）字节。执行 `strcpy` 后，`$ebp+4` 从 `0x08049259` 变成 `0x08049196`；继续执行输出 `being hacked`，进程退出 0。
- 这次构建启用了 `-fno-stack-protector`、`-no-pie`；`GNU_STACK` 为 `RW`，没有 `E`，也没有使用 `-z execstack`。`/proc/sys/kernel/randomize_va_space` 为 2。
- 另外执行了 `make check`：退出状态为 0，但没有输出 `being hacked`。该目标仍按旧 `hack` 的命令行接口并从错误目录调用程序，不能作为本次验证的依据；本文使用直接构建并运行 `./hack` 的结果。

完整推导、命令和证据见 [Lab 3.2 README](../labs/lab03/t02-stack-and-control-flow/README.md)。结论只适用于这次源码、编译器和编译选项。

## 构建复核：369cd81

目标为 IA-32 Linux，使用 GCC 13.3.0 multilib 和 Python 3.12.3。以下为历史记录，不代表当前构建目录的状态。

| 实验 | 实际检查 | 观察结果 |
| --- | --- | --- |
| 01 | check 和默认 1024 阶乘法 | 交换后为 191、2021；普通与 Kahan 绝对误差分别为 0.046325637、0.000000046。完整规模两个中心样本均为 291.819275，未比较整个矩阵 |
| 02 | check，人工核对打印值 | 地址相差 4 字节，按位与为 4，五个比较结果依次为 1、0、1、0、1。转换输出只代表本次构建，见[语言限制](../labs/lab02/details/t02-float-conversion.md) |
| 03 | 编译三个程序，仅运行 calls 和 bug 的普通输入 | 按值调用后为 15、22，按地址调用后为 22、15；普通输入回显 hello。未重跑控制流覆盖 |
| 04 | check、check-bomb | 七行文本逐项匹配，原程序接受汇总输入 |
| 05 | 核对目录与文档 | 未重新生成或执行关卡输入，见下方历史记录 |
| 06 | inspect、check；切换学号后再恢复默认 | 三轮检查通过；后四阶段使用附件固定数据，见[版本差异](../labs/lab06/details/materials.md) |

另对 lab01、02、03、04、06 的 24 个独立构建目标，逐个清理后重建。17 个可执行文件经 readelf 确认为 ELF32，7 个文本目标分别通过对应的 check-tNN。单题构建成功不代表执行了每个程序。

## 既有验证记录

以下为更早的仓库记录，不计入 369cd81 的构建复核。lab01、02 使用 GCC 的 -m32 -O2，lab03 使用 -m32 -O0 -g。此前 GDB 确认 lab03 返回地址偏移为 28 字节，受控示例进入 hacker。lab04 七阶段通过。lab06 六阶段链接运行，最后两阶段不匹配 PDF 的十字符目标。

### lab05

历史记录中普通关卡和 Nitro 均通过。Nitro 每个进程连续接收五次输入。Makefile 的循环未逐次强制失败退出，不能仅凭循环最终退出码推断每轮均成功。各题产物与入口见[实验五](../labs/lab05/README.md)。
