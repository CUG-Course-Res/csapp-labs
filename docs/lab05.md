# lab05 实现说明

## 题目对应

本实验要求完成 `smoke` 和 `fizz` 两个关卡 , 把缓冲区长度 , 返回地址 , 参数位置和 cookie 组织成输入字节序列 . 工具文件是 [../labs/lab05/tools/make_exploits.py](../labs/lab05/tools/make_exploits.py) , 原始材料位于 [../labs/lab05/materials/](../labs/lab05/materials/) .

## 输入 -> 处理 -> 输出

- 目标程序的栈布局 -> 使用 `107` 字节填充到返回地址 -> 得到 `smoke` 输入 .
- 填充长度 , `fizz` 地址 , 参数占位和 cookie -> 按小端序拼接 32 位整数 -> 得到 `fizz` 输入 .
- 十六进制字节串 -> 交给课程提供的 `hex2raw` -> 再由 32 位 Linux 下的 `bufbomb` 验证 .

默认 cookie 是当前材料对应的 `0x420e0c1b` . 如果课程环境为不同学生生成 cookie , 应显式传入实际值 .

## 运行

```sh
make
make check
cat build/smoke.hex
cat build/fizz.hex
```

当前 Makefile 验证的是输入长度和关键地址字节 . 真实关卡验证应在目标 Linux 环境中运行 `hex2raw` 和 `bufbomb` , 并用 GDB 检查栈布局 , 具体命令如下 .

在远端验证时 , 应使用同一个用户号生成 cookie 并运行目标程序 :

```sh
userid=<your-user-id>
cookie=$(./materials/makecookie "$userid")
python3 tools/make_exploits.py --cookie "$cookie" --output-dir build
./materials/hex2raw < build/smoke.hex | ./materials/bufbomb -u "$userid"
./materials/hex2raw < build/fizz.hex | ./materials/bufbomb -u "$userid"
```
