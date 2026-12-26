# 为什么每一步减去的是下一个奇数？

先运行脚本，得到它写出的九项：

```sh
python3 t03-phase2-loop/solve.py
```

```text
134 133 130 125 118 109 98 85 70
```

回到循环体，看这个差是怎样从指令里算出来的：

```asm
 8049536: mov    -0x30(%ebp,%eax,4),%edx
...
 8049540: mov    -0x30(%ebp,%eax,4),%ecx
 8049544: mov    -0xc(%ebp),%ebx
 8049547: mov    $0x0,%eax
 804954c: sub    %ebx,%eax
 804954e: add    %eax,%eax
 8049550: add    %ecx,%eax
 8049552: add    $0x1,%eax
 8049555: cmp    %eax,%edx
```

`%edx` 是 `arr[i]`，`%ecx` 是 `arr[i-1]`。从 `%eax = 0` 减去 `%ebx = i`，再自身相加，得到 `-2i`；加上 `%ecx` 和 1，就是 `arr[i-1] - 2i + 1`。循环里比较的等式是：

```text
arr[i] = arr[i-1] - 2i + 1 = arr[i-1] - (2i - 1)
```

`i` 从 1 到 8。初值 `arr[0] = 0x86 = 134`，所以依次减去 1、3、5、…、15。前 $i$ 个奇数之和是 $i^2$，同样可以迅速得到末项 $134 - 8^2 = 70$。脚本里的 `range(1, 9)` 正好给出 1 到 8 八个 `index`，每轮算 `2 * index - 1`，再用 `values[-1]` 接上前一项；最后一轮用 `" ".join(...)` 把九项写成一行。

[源码](../t03-phase2-loop/solve.py) · [实验目录](../README.md)
