# 为什么同一个进程里要连续成功五次？

以下命令在 `labs/lab05` 目录运行。

## 先把一次 `bufbomb -n` 的输出分行

用[同一份输入](../t06-kaboom/README.md)连续拼五份，喂给一个 `bufbomb -n` 进程。终端里依次出现五行 `KABOOM!`，前四行后面各跟一个 `Keep going`，第五行之后是 `VALID` 和 `NICE JOB!`。只用一个 `grep -c "VALID"` 会得到 1，但这不代表只通过了一轮；同样，`KABOOM!` 的五行说明五次都走到了成功分支。

## 再看 `validate(5)` 每次减了什么

`testn` 每成功一轮都调用 `validate(5)`。在 `validate` 中，参数 5 被用来索引 `0x804d134` 处的全局计数器：

```asm
 8049e0d: mov    0x8(%ebp),%eax
 8049e10: mov    0x804d134(,%eax,4),%eax
 8049e17: lea    -0x1(%eax),%edx
 8049e1a: mov    0x8(%ebp),%eax
 8049e1d: mov    %edx,0x804d134(,%eax,4)
 8049e24: mov    0x8(%ebp),%eax
 8049e27: mov    0x804d134(,%eax,4),%eax
 8049e2e: test   %eax,%eax
 8049e30: jle    8049e47
 8049e35: push   $0x804b4f2
 8049e3a: call   puts@plt
```

`0x804b4f2` 处的字符串是 `Keep going`，`0x804b4fd` 处是 `VALID`。每次调用先把计数减一，减后仍大于零就打印 `Keep going`，到零才走 `VALID` 分支。这个计数是进程里的全局数据，所以只有同一个 `bufbomb -n` 进程里的连续五次成功，才能把它一路减到零。

## 那“只成功一次”能说明什么

在同一个进程里，若只成功一次，计数只减一，输出还会停在 `Keep going`；若每次都重新启动程序，计数每次从初值开始，也到不了 `VALID`。因此应看五条 `KABOOM!` 以及最后一条 `VALID`，不能把其中一次的结果当作五次都可靠的证据。`make check-bufbomb` 的循环也不适合单独作证：它没有在某一轮失败时立即中止，退出码可能只看最后一次命令。

[源码](../t06-kaboom/) · [实验目录](../README.md)
