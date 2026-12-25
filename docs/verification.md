# SSH 验证记录

## 构建复核：369cd81

构建版本 `369cd812a788ca39b1a5ef7b622ddff5936edac1`，主机 `zelong_sun_231`，Ubuntu x86-64，GCC 13.3.0 multilib、Python 3.12.3。在独立 Git 工作树中验证，没有复制旧 build 目录。后续文档整理不改变本次构建输入。

| 实验 | 实际检查 | 观察结果 |
| --- | --- | --- |
| 01 | check 和默认 1024 阶乘法 | 交换后为 191、2021；普通与 Kahan 绝对误差分别为 0.046325637、0.000000046。完整规模两个中心样本均为 291.819275，未比较整个矩阵 |
| 02 | check，人工核对打印值 | 地址相差 4 字节，按位与为 4，五个比较结果依次为 1、0、1、0、1。转换输出只代表本次构建，见[语言限制](lab02.md) |
| 03 | 编译三个程序，仅运行 calls 和 bug 的普通输入 | 按值调用后为 15、22，按地址调用后为 22、15；普通输入回显 hello。未重跑控制流覆盖 |
| 04 | check、check-bomb | 七行文本逐项匹配，原程序接受汇总输入 |
| 05 | 核对目录与文档 | 未重新生成或执行关卡输入，见下方历史记录 |
| 06 | inspect、check；切换学号后再恢复默认 | 三轮检查通过；后四阶段使用附件固定数据，见[版本差异](lab06.md) |

另从实验 README 提取 lab01、02、03、04、06 的 24 个独立构建目标，逐个清理后重建。17 个可执行文件经 readelf 确认为 ELF32，7 个文本目标分别通过对应的 check-tNN。单题构建成功不代表执行了每个程序。

## 从仓库根目录复核

```sh
set -e
for lab in lab01 lab02 lab03 lab04 lab06; do
    make -C "labs/$lab" clean
    make -C "labs/$lab" all
done
make -C labs/lab01 check
./labs/lab01/build/t03-matrix-cache
make -C labs/lab02 check
(cd labs/lab03 && ./build/t01-calls && ./build/t02-stack-and-control-flow/bug hello)
make -C labs/lab04 check check-bomb
make -C labs/lab06 inspect check
make -C labs/lab06 check STUDENT_ID=123456789
make -C labs/lab06 check
```

## 既有验证记录

以下为更早的仓库记录，不计入 369cd81 的构建复核。lab01、02 使用 GCC 的 -m32 -O2，lab03 使用 -m32 -O0 -g。此前 GDB 确认 lab03 返回地址偏移为 28 字节，受控示例进入 hacker。lab04 七阶段通过。lab06 六阶段链接运行，最后两阶段不匹配 PDF 的十字符目标。

### lab05

```sh
cd labs/lab05
make clean
userid=20241003223
make USER_ID="$userid"
make check
make USER_ID="$userid" check-bufbomb
```

历史记录中普通关卡和 Nitro 均通过。Nitro 每个进程连续接收五次输入。Makefile 的循环未逐次强制失败退出，不能仅凭循环最终退出码推断每轮均成功。各题产物与入口见[实验五](../labs/lab05/README.md)。
