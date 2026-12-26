# 实验验证记录

## Lab 6 phase1、phase2 复核（2026-12-26）

在 SSH 服务器的 `labs/lab06` 用 `make -B build/t01-data build/t02-text` 重新生成两份对象并与 `materials/main.o` 链接（GCC 13.3）。结果为：

- `build/t01-data` 和 `build/t02-text` 都只输出 `20241003223` 和换行。
- `build/t01-data.o` 与 `materials/phase1.o` 同为 1552 字节；`cmp -l` 共 99 条差异，换成从 0 开始的偏移为 250–349，全部在 `.data` 的文件范围 96–451 内。
- `build/t02-text.o` 与 `materials/phase2.o` 同为 1508 字节；`cmp -l` 共 49 条差异，换算后的偏移为 200–248，全部在 `.text` 的文件范围 52–266 内。
- 本轮 `make check` 整体退出 0；它同时检查了全部六个阶段。本段只逐项复核 phase1、phase2 的当前输出，后四阶段的材料差异仍见对应页面。

完整推导、命令和证据见 [phase1 README](../labs/lab06/t01-data/README.md) 与 [phase2 README](../labs/lab06/t02-text/README.md)。

## Lab 6 phase5、phase6 按附件示例学号验收（2026-12-26）

按已确认的课程口径，老师这套材料沿用了往届学生的示例学号 `191220086`。本仓库以附件附带的这串九位示例学号及其输出为验收基准；它不需要等于现在的学号 `20241003223`。

- [链接与 ELF 题目](../labs/lab06/materials/题目_链接与ELF.pdf)中的十字符 `?K?b[Sl?Q@` 来自另一套数据的示例，不是这套附件的目标；拿它来比对本套九字符附件会得到错误结论。
- 两个附件里的原始数据都是九字符 `191220086`，后面紧跟零字节。当前补丁链接后，`build/t05-relocation` 输出 `UuUHH[[!?`，`build/t06-pic` 输出 `a*aTTgg-K`；两者都是九字符加换行，`wc -c` 均为 10，按附件口径验收通过。
- 恢复重定位和取址函数不会改变逐字符编码的长度。
- 服务器课程档案 `_csapp-course-archive-2026-11-29/res/lab06/` 中的 phase5.o、phase6.o 和题目 PDF 与仓库中对应文件的 SHA-256 分别相同（phase5.o `6cfcffc7…`，phase6.o `a9bdaf83…`，PDF `de413ef0…`），是同一套沿用的示例材料。

## Lab 6 phase3、phase4 按附件示例学号验收（2026-12-26）

- 当前 `build/t03-symbol` 和 `build/t04-switch` 都输出 `191220086`。这两个模块的循环边界都是 `cmp $0x8` 后 `jbe`，只走九个字符；phase 3 的映射表和 phase 4 的 `output = b"191220086"` 也按这个长度构造。
- 按上述口径，`191220086` 是附件沿用的示例学号，phase3、phase4 按它验收通过；它不是当前学号 `20241003223`。phase1、phase2 的 `STUDENT_ID ?= 20241003223` 是本仓库写入的真实学号，这两种“学号”来源不同，不要求统一。
- 只改映射或跳转表无法增加循环次数：如果硬要输出 11 位的 `20241003223`，这两关的固定循环长度不够。按当前材料，正确目标就是九字符的 `191220086`。详见 [Lab 6 材料说明](../labs/lab06/details/materials.md)。

## Lab 5 六个阶段复核（2026-12-26）

在 SSH 服务器的 `labs/lab05` 重建六份十六进制输入，经 `materials/hex2raw` 转成二进制后用仓库自带的 `materials/bufbomb` 直接运行。按仓库 Makefile 默认的 `USER_ID=20241003223`，`materials/makecookie` 给出 cookie `0x6a64d17e`。结果为：

- smoke 打印 `Smoke!: You called smoke()`、`VALID` 和 `NICE JOB!`，退出状态为 0。GDB 在调用 `Gets` 前看到 `getbuf` 的 `$ebp+4` 为 `0x08049584`，返回后变为 `0x080493d5`，与缓冲区起点 `$ebp-0x67` 相差 `0x6b` 字节；继续执行在 `0x080493d5` 的 `smoke` 第一条指令停下。
- fizz 打印 `Fizz!: You called fizz(0x6a64d17e)`、`VALID` 和 `NICE JOB!`，退出状态为 0。GDB 在 `Gets` 返回后看到从 `$ebp+4` 起三个字为 `0x08049402`、`0x00000000`、`0x6a64d17e`；在 `fizz` 的 `0x8049408` 看到 `0x8(%ebp)` 与 `0x804d1a0` 处的全局 cookie 均为 `0x6a64d17e`。用 `--cookie 0x6a64d17f` 生成的输入打印 `Misfire: You called fizz(0x6a64d17f)`，没有 `VALID`，退出状态仍为 0。
- 用原题文档给出的 `0809NJU064` 时，`makecookie` 给出 `0x420e0c1b`；按该 cookie 重新生成 fizz 输入后，smoke 和 fizz 也都通过了相同的 `VALID` / `NICE JOB!` 检查。仓库把当前学号 `20241003223` 作为 Lab5 的默认 userid，所有扩展阶段都按这个值验证；`0809NJU064` 按题面示例保留，它在 smoke、fizz 两关也通过。两者是不同的 userid，均能生成各自的 cookie，不要求相同。
- bang 输出 `Bang!: You set global_value to 0x6a64d17e`、`VALID` 和 `NICE JOB!`。GDB 在 `Gets` 返回后看到返回地址改为缓冲区 `0x55683359`，`global_value` 仍为 0；在 `bang` 入口看到它已变成 cookie。GDB 的 `info proc mappings` 显示 `0x55587000`–`0x55687000` 为 `rwxp`。
- rumble 原来把字符串放在帧内偏移 32，虽然 `eval2equal` 返回 1、`validate(3)` 打印 `VALID`，但 `printf` 的栈使用把字符串覆盖了，`Rumble!` 行是乱码。把字符串移到偏移 88（本次地址 `0x556833b1`）后输出完整的 `Rumble!: You called rumble("6A64D17E")`、`VALID` 和 `NICE JOB!`；GDB 在 `0x8049526` 的栈顶实参里读到该地址，`eval2equal` 返回 `%eax = 1`。
- boom 输出 `Boom!: getbuf returned 0x6a64d17e`、`VALID` 和 `NICE JOB!`。GDB 在 `getbuf` 中看到保存的 `%ebp` 已恢复为 `0x556833e0`、返回地址为缓冲区 `0x55683359`；回到 `test` 的 `0x8049584` 时 `%eax` 是 cookie，`%ebp` 也恢复，两次 `uniqueval` 的值相等（本次为 `0x2b6484`）。
- kaboom 用同一个 `bufbomb -n` 进程读入五份输入，得到五次 `KABOOM!: getbufn returned 0x6a64d17e`、四次 `Keep going`，最后一次之后才出现 `VALID`。GDB 记录的五次缓冲区起点为 `0x556830d1`、`0x55683071`、`0x55683101`、`0x556830f1`、`0x556830c1`；固定入口 `0x55683140` 与它们的距离为 63 到 207 字节，都落在 300 字节 NOP 滑道内，恢复后的 `%ebp` 与 `testn` 调用前一致。

完整推导、命令和证据见 [smoke README](../labs/lab05/t01-smoke/README.md)、[fizz README](../labs/lab05/t02-fizz/README.md)、[bang README](../labs/lab05/t03-bang/README.md)、[rumble README](../labs/lab05/t04-rumble/README.md)、[boom README](../labs/lab05/t05-boom/README.md) 与 [kaboom README](../labs/lab05/t06-kaboom/README.md)。

重建后 `make check-bufbomb` 的退出状态为 0；该目标的循环没有在某一项失败时立即停止，因此这里不把它的最终退出码当作逐项、逐轮证据，以上结果来自对每次输出的直接计数。

## Lab 4 phase0–phase6 复核（2026-12-26）

在 SSH 服务器的 `labs/lab04` 用 `make -B build/phase0-6.txt` 重新生成七行解答，再运行仓库自带的 `materials/bomb`（IA-32，ET_EXEC；GDB 15.0.50）。结果为：

- 七行解答依次通过，最后打印 `Congratulations! You've defused the bomb!`，退出状态为 0。
- 删去第一行末尾的句点后，`Well done! You seem to have warmed up!` 不再出现，该位置打印 `BOOM!!!` 和 `The bomb has blown up.`；程序继续处理后六行，退出状态仍是 0。GDB 停在 `strings_not_equal` 返回后的 `0x804946a`，`%eax` 从正确输入的 0 变为 1。
- 把第二行第一个数从 `1107296256` 改成 `1107296257` 后，phase0 仍通过，phase1 打印 `BOOM!!!`，之后的阶段继续通过。GDB 在 `sscanf` 返回后的 `0x80494ac` 看到 `%eax = 2`；`-0x18(%ebp)` 的八个字节为 `0x42000000 0x41a2ed09`，分别等于输入的两个整数。单步越过成功分支的 `mov $0x1,%eax` 后，`%eax = 1`。
- phase2（选做）的九项数组在 `0x8049514` 处读出为 `134 133 130 125 118 109 98 85 70`，解析函数返回 `%eax = 1`；循环结束后单步 `mov $0x1,%eax`，`%eax` 从 70 变为 1。把第三行首项改为 135 后，phase2 打印 `BOOM!!!`，后面的阶段仍继续执行。
- phase3 的十组 `x` 与 `y` 配对（`254 189` 等）全部通过原程序；GDB 在 `0x80495c5` 看到 `%eax = 0`，单步到跳转目标 `0x80495d3`，汇合点处 `-0xc` 与 `-0x18` 均为 189。把第四行改为 `254 190` 后打印 `BOOM!!!`，后面的阶段继续。
- phase4 的第五行输入 `1 13` 被 `sscanf` 读入；GDB 在 `0x8049741` 看到 `func4(arr, 1, 13)` 返回 `%eax = 456`。对 `0 ≤ x, y ≤ 35` 逐个运行原程序，只有 `(1, 13)` 通过；`1 12` 和 `2 13` 都会打印 `BOOM!!!`。
- phase5 的第六行输入 `0 48` 在循环头 `0x8049848` 的 GDB 记录中依次经过 `0 → 10 → 1 → 2 → 14 → 6 → 15`，最终 `count = 6`、`sum = 48`；`8 48`（同和 7 步）与 `0 47` 都打印 `BOOM!!!`。
- phase6 的第七行输入 `5 6 2 7 3 4 1` 通过；GDB 在 `0x804990f` 看到该排列，在 `0x8049954` 看到七个节点指针，沿重连后的链表读出的节点值为 `0 2 3 5 6 7 9`。换成 `5 6 2 7 3 1 4` 或带重复值的 `5 6 2 7 3 4 4` 都会打印 `BOOM!!!`。

完整推导、命令和证据见 [Lab 4 phase0 README](../labs/lab04/t01-phase0-string/README.md)、[phase1 README](../labs/lab04/t02-phase1-float/README.md)、[phase2 README](../labs/lab04/t03-phase2-loop/README.md)、[phase3 README](../labs/lab04/t04-phase3-switch/README.md)、[phase4 README](../labs/lab04/t05-phase4-arithmetic/README.md)、[phase5 README](../labs/lab04/t06-phase5-chain/README.md) 与 [phase6 README](../labs/lab04/t07-phase6-arguments/README.md)。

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

以下为更早的仓库记录，不计入 369cd81 的构建复核。lab01、02 使用 GCC 的 -m32 -O2，lab03 使用 -m32 -O0 -g。此前 GDB 确认 lab03 返回地址偏移为 28 字节，受控示例进入 hacker。lab04 七阶段通过。lab06 六阶段链接运行，后四阶段使用的是附件沿用的示例学号口径。

### lab05

历史记录中普通关卡和 Nitro 均通过。Nitro 每个进程连续接收五次输入。Makefile 的循环未逐次强制失败退出，不能仅凭循环最终退出码推断每轮均成功。各题产物与入口见[实验五](../labs/lab05/README.md)。
