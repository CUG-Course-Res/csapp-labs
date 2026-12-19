# 实验五 缓冲区溢出攻击

本实验在受控的 32 位 Linux 程序中观察函数调用 , 栈帧和缓冲区越界之间的关系 , 并理解缓冲区溢出的原理与防范方式 .

## 实验内容

1. 完成 `smoke` 关卡 .
2. 完成 `fizz` 关卡 .
3. 完成 `bang` 关卡 .
4. 完成 `rumble` 关卡 .
5. 完成 `boom` 关卡 .
6. 完成 Nitro 模式的 `kaboom` 关卡 .
7. 结合反汇编和调试过程说明缓冲区溢出的原理 , 影响和防范方式 .
8. 实际分析时以本目录提供的程序和实验文档为准 , 不直接套用课程视频中的程序结论 .

## 实现文件

- [./Makefile](./Makefile) : 生成并检查六个关卡的十六进制输入 , 并在 Linux 环境中运行目标程序验证 .
- [./tools/make_exploits.py](./tools/make_exploits.py) : 按目标程序的栈布局生成六个关卡的输入 .
- [./materials/](./materials/) : 原始目标程序和辅助工具 .

## 运行

```sh
make
make check
make check-bufbomb
cat build/smoke.hex
cat build/fizz.hex
```

`make check` 只检查 payload 的结构和目标地址 . `make check-bufbomb` 会在提供的 32 位 `bufbomb` 上实际验证五个普通关卡和五次 Nitro 运行 . Nitro 的一次运行必须接收五个连续 payload , 不能把五个 payload 分别交给五个独立进程 .

脚本默认使用本仓库材料对应的 cookie `0x6a64d17e` . 如果实验环境为每位同学生成不同 cookie , 可以显式传入 :

```sh
python3 tools/make_exploits.py --cookie 0x420e0c1b --output-dir build
```

生成的文件是交给 `hex2raw` 的输入 , 不是在当前 macOS 上直接运行 `bufbomb` 的证明 . 真实验证应在 32 位 Linux 环境中结合目标程序和 GDB 完成 , 具体命令如下 .

使用具体用户号完成真实验证时 , 应先生成该用户对应的 cookie , 再把同一个用户号传给 `bufbomb` :

```sh
userid=<your-user-id>
cookie=$(./materials/makecookie "$userid")
python3 tools/make_exploits.py --cookie "$cookie" --output-dir build
./materials/hex2raw < build/smoke.hex | ./materials/bufbomb -u "$userid"
./materials/hex2raw < build/fizz.hex | ./materials/bufbomb -u "$userid"
```

对于 Nitro , 需要把五个 payload 连续写入同一个 `bufbomb -n` 进程 :

```sh
for run in 1 2 3 4 5; do
    for payload in 1 2 3 4 5; do
        ./materials/hex2raw < build/kaboom.hex
    done | ./materials/bufbomb -u "$userid" -n
done
```

## 阅读入口

- [../../docs/lab05.md](../../docs/lab05.md) : 说明填充长度 , 地址和参数布局 .
- [./实验五.pdf](./实验五.pdf) : 本班实验范围和原始要求 .
