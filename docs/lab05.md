# lab05 实现说明

## 题目对应

本实验在受控的 32 位 Linux 程序中观察函数调用 , 栈帧和缓冲区越界之间的关系 , 并把栈布局转换为 `hex2raw` 可以读取的字节序列 . 工具文件是 [../labs/lab05/tools/make_exploits.py](../labs/lab05/tools/make_exploits.py) , 原始材料位于 [../labs/lab05/materials/](../labs/lab05/materials/) .

## 阶段结果

| 关卡 | 关键构造 | 生成文件 |
| --- | --- | --- |
| `smoke` | 107 字节填充后覆盖返回地址 | `build/smoke.hex` |
| `fizz` | 覆盖返回地址并把 cookie 放入参数位置 | `build/fizz.hex` |
| `bang` | 注入写入全局变量并返回到 `bang` 的短指令序列 | `build/bang.hex` |
| `rumble` | 在栈中放置 cookie 的十六进制字符串并调用 `rumble` | `build/rumble.hex` |
| `boom` | 调整保存的 EBP , 注入 cookie 并返回到 `test` | `build/boom.hex` |
| `kaboom` | Nitro 模式下使用 NOP sled , 修正 EBP 后调用 `testn` | `build/kaboom.hex` |

脚本中的普通关卡返回地址偏移为 107 字节 . Nitro 关卡的返回地址偏移为 739 字节 , 保存的 EBP 位于 735 字节处 . `kaboom` 使用 `lea ebp, [esp+0x28]` 修正 `testn` 需要的栈帧关系 .

## 运行

```sh
make
make check
make check-bufbomb
```

`make check` 只检查 payload 的结构和目标地址 . `make check-bufbomb` 会在提供的 32 位 `bufbomb` 上实际验证五个普通关卡和五次 Nitro 运行 . Nitro 的一次运行必须接收五个连续 payload , 不能把五个 payload 分别交给五个独立进程 .

默认 cookie 是当前仓库材料对应的 `0x6a64d17e` . 如果实验环境为每位同学生成不同 cookie , 应先生成实际值 :

```sh
userid=<your-user-id>
cookie=$(./materials/makecookie "$userid")
python3 tools/make_exploits.py --cookie "$cookie" --output-dir build
```

普通关卡可以逐个验证 :

```sh
./materials/hex2raw < build/smoke.hex | ./materials/bufbomb -u "$userid"
./materials/hex2raw < build/fizz.hex | ./materials/bufbomb -u "$userid"
./materials/hex2raw < build/bang.hex | ./materials/bufbomb -u "$userid"
./materials/hex2raw < build/rumble.hex | ./materials/bufbomb -u "$userid"
./materials/hex2raw < build/boom.hex | ./materials/bufbomb -u "$userid"
```

Nitro 的每次运行都要把五个 payload 写入同一个进程 :

```sh
for run in 1 2 3 4 5; do
    for payload in 1 2 3 4 5; do
        ./materials/hex2raw < build/kaboom.hex
    done | ./materials/bufbomb -u "$userid" -n
done
```

## 环境边界

`bufbomb` 和 `hex2raw` 是实验提供的 Linux 目标程序 . macOS 可以生成和阅读十六进制输入 , 但不能替代 32 位 Linux 上的真实验证 . 栈地址 , 返回地址和 Nitro 的 NOP sled 目标地址都依赖题目提供的目标程序和运行布局 .
