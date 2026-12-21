# lab05 实现说明

lab05 把栈布局转换成 `hex2raw` 可以读取的字节序列 .
每个关卡都有独立的 `tNN-` 目录 , 共享的小端编码函数位于 `tools/payload_common.py` .

## t01-smoke

107 字节填充覆盖到保存的返回地址 , 后面写入 `smoke` 的小端地址 .

```sh
cd labs/lab05
userid=20241003223
make build/t01-smoke.hex USER_ID="$userid"
./materials/hex2raw < build/t01-smoke.hex | ./materials/bufbomb -u "$userid"
```

这是实验 PDF 中的课程要求 .

## t02-fizz

在返回地址后继续放置占位栈槽和 cookie , 使 `fizz` 按 32 位调用约定读取参数 .

```sh
make build/t02-fizz.hex USER_ID="$userid"
./materials/hex2raw < build/t02-fizz.hex | ./materials/bufbomb -u "$userid"
```

这是实验 PDF 中的课程要求 .

## t03-bang

短指令序列先把 cookie 写入 `global_value` , 再通过返回地址进入 `bang` .

```sh
make build/t03-bang.hex USER_ID="$userid"
./materials/hex2raw < build/t03-bang.hex | ./materials/bufbomb -u "$userid"
```

## t04-rumble

将 cookie 转成 ASCII 十六进制字符串 , 把字符串地址作为参数传给 `rumble` .

```sh
make build/t04-rumble.hex USER_ID="$userid"
./materials/hex2raw < build/t04-rumble.hex | ./materials/bufbomb -u "$userid"
```

## t05-boom

同时处理保存的 EBP 和返回地址 , 让 `test` 在预期的栈帧关系下读取 cookie.

```sh
make build/t05-boom.hex USER_ID="$userid"
./materials/hex2raw < build/t05-boom.hex | ./materials/bufbomb -u "$userid"
```

## t06-kaboom

Nitro 模式会改变栈的位置 .
payload 使用 NOP sled , 修正 EBP , 再调用 `testn` , 并且必须连续输入同一个进程 .

```sh
make build/t06-kaboom.hex USER_ID="$userid"
for run in 1 2 3 4 5; do
    for payload in 1 2 3 4 5; do
        ./materials/hex2raw < build/t06-kaboom.hex
    done | ./materials/bufbomb -u "$userid" -n
done
```

## 参数来源

在 SSH 231 上直接运行 :

```sh
make clean
make USER_ID="$userid"
```

Makefile 会调用 `materials/makecookie` 计算 cookie , 再把同一个 cookie 传给每个题目的脚本 .
如果手动传入 `COOKIE` , 必须保证它和 `USER_ID` 对应 .

## 汇总检查

```sh
make check
make USER_ID="$userid" check-bufbomb
```

`make check` 只检查每题 payload 的结构和目标地址 .
`check-bufbomb` 才会在提供的 32 位程序上实际运行 .
