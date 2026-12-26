# phase4（扩展）：递归调用返回的值代表什么？

phase4 是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 4（递归调用和栈）。它把一段 36 个整数的数组交给递归函数 `func4`，要求这个函数返回 456，并且把区间向左右各扩一个元素后，最大值不能还是 456。下面的地址、数据和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 先把数组和两个边界交给 func4

`phase_4` 先用 `rep movsl` 把 `0x804a240` 处的 36 个整数复制到栈上的 `-0xac(%ebp)`，再用 `"%d %d"` 读两个整数：第一个存在 `-0xb0(%ebp)`，记作 `x`；第二个存在 `-0xb4(%ebp)`，记作 `y`。把这两个数压栈后调用 `func4`：

```asm
 8049721: mov    -0xb4(%ebp),%edx
 8049727: mov    -0xb0(%ebp),%eax
...
 8049730: push   %edx
 8049731: push   %eax
 8049732: lea    -0xac(%ebp),%eax
 8049738: push   %eax
 8049739: call   8049654 <func4>
...
 8049741: cmp    $0x1c8,%eax
 8049746: je     8049757 <phase_4+0x90>
 8049748: call   8049ec9 <explode_bomb>
```

三个实参的先后顺序把它变成 `func4(arr, x, y)`。返回值在 `%eax`，与 `0x1c8`（十进制 456）比较；不是 456 就爆炸。用 GDB 看这份数组的内容：

```gdb
x/36dw 0x804a240
```

```text
0x804a240:	498	387	204	456
0x804a250:	96	300	141	231
0x804a260:	125	7	409	269
0x804a270:	158	37	490	508
0x804a280:	13	337	401	502
0x804a290:	270	183	407	48
0x804a2a0:	474	375	224	193
0x804a2b0:	208	93	282	95
0x804a2c0:	323	452	9	170
```

## func4 返回的是哪一项

```sh
objdump -M att --no-show-raw-insn --disassemble=func4 materials/bomb
```

```asm
08049654 <func4>:
...
 804965a: mov    0xc(%ebp),%edx
 804965d: mov    0x10(%ebp),%eax
 8049660: add    %edx,%eax
...
 8049669: sar    $1,%eax
 804966b: mov    %eax,-0xc(%ebp)
 804966e: mov    0xc(%ebp),%eax
 8049671: cmp    0x10(%ebp),%eax
 8049674: jl     8049689 <func4+0x35>
 8049676: mov    0x10(%ebp),%eax
 8049679: lea    0x0(,%eax,4),%edx
 8049680: mov    0x8(%ebp),%eax
 8049683: add    %edx,%eax
 8049685: mov    (%eax),%eax
...
 8049689: sub    $0x4,%esp
 804968c: push   -0xc(%ebp)
 804968f: push   0xc(%ebp)
 8049692: push   0x8(%ebp)
 8049695: call   8049654 <func4>
...
 80496a0: mov    -0xc(%ebp),%eax
 80496a3: add    $0x1,%eax
...
 80496b0: call   8049654 <func4>
...
 80496bb: mov    -0x14(%ebp),%eax
 80496be: cmp    %eax,-0x10(%ebp)
 80496c1: cmovge -0x10(%ebp),%eax
 80496c5: leave
 80496c6: ret
```

三个形参分别是数组地址、左边界 `left` 和右边界 `right`。`0x804965a`–`0x8049669` 用 `(left + right)` 再右移一格算出中点 `mid`；本题的下标都非负，所以就是取整除法。`cmp 0x10(%ebp),%eax; jl` 判断 `left < right`：如果已到单个元素，就用 `right` 作为下标取 `arr[right]` 返回；否则先用 `(arr, left, mid)` 递归，再用 `(arr, mid+1, right)` 递归。两次结果按下面的比较合并：

```asm
 80496bb: mov    -0x14(%ebp),%eax
 80496be: cmp    %eax,-0x10(%ebp)
 80496c1: cmovge -0x10(%ebp),%eax
```

`cmovge` 在第一个返回值大于等于第二个时把 `%eax` 换成第一个，否则保持第二个。把这段递归写成式子就是：

```text
func4(arr, left, right):
    mid = (left + right) / 2
    if left >= right: return arr[right]
    a = func4(arr, left, mid)
    b = func4(arr, mid + 1, right)
    return max(a, b)
```

**它返回的是闭区间 `[left, right]` 里的最大值，是数组元素的值，不是下标。**数组下标只有 0 到 35；返回的 456 是 `arr[3]` 的内容。

## 哪些区间会让最大值刚好是 456

从数组可以看出，数值 456 只出现在下标 3；比它大的元素有 `arr[0] = 498`、`arr[14] = 490`、`arr[15] = 508` 等。要让 `func4(arr, x, y)` 返回 456，区间必须包含下标 3，同时不能包含任何更大的元素。初看可能的范围是：

```text
x ∈ {1, 2, 3},   y ∈ {3, 4, ..., 13}
```

`phase_4` 接下来还有两条边界检查。第一条针对左边界：如果 `x > 0`，就调用 `func4(arr, x-1, y)`，返回值若仍是 456 就爆炸。

```asm
 8049757: mov    -0xb0(%ebp),%eax
 804975d: test   %eax,%eax
 804975f: jle    8049797 <phase_4+0xd0>
...
 804977c: call   8049654 <func4>
 8049784: cmp    $0x1c8,%eax
 8049789: jne    8049797 <phase_4+0xd0>
 804978b: call   8049ec9 <explode_bomb>
```

`x = 2` 或 3 时，区间减一后仍包含 `arr[3]`，最大值保持 456，因此被拒绝；`x = 1` 时区间扩到 `x-1 = 0`，新加入 `arr[0] = 498`，最大值变成 498，反而通过。

第二条针对右边界：`y <= 34` 时检查 `func4(arr, x, y+1)`，若结果还是 456 就爆炸（`0x8049797`–`0x80497ca`）。对 `y <= 12`，扩一格后最大值仍是 456，会被拒绝；`y = 13` 时右邻是 `arr[14] = 490`，最大值变成 490，于是通过。两条检查合起来只剩：

```text
1 13
```

[phase4 的解题脚本](solve.py) 直接写出这两个边界。本次在 `0 ≤ x, y ≤ 35` 的范围内逐个运行原程序，只有 `(1, 13)` 出现 phase4 的成功消息；`1 12` 和 `2 13` 都打印 `BOOM!!!`。

## 用原程序确认

```sh
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

第五行是本题输入。phase4 通过后会出现 `So you got that one.  Try this one.`。把第五行换成 `1 12` 或 `2 13` 后，这条消息消失，phase4 的比较处打印 `BOOM!!!`，后两阶段仍继续运行。

## 在 GDB 里看输入和返回值

```gdb
set pagination off
break *0x8049721
break *0x8049741
run build/phase0-6.txt
x/wd $ebp-0xb0
x/wd $ebp-0xb4
continue
p/d $eax
continue
```

```text
Breakpoint 1, 0x08049721 in phase_4 ()
0xffffda48:	1
0xffffda44:	13
Breakpoint 2, 0x08049741 in phase_4 ()
$1 = 456
```

第一处断点确认 `x = 1`、`y = 13` 已经写进局部变量；第二处停在 `cmp $0x1c8,%eax` 之前，`%eax = 456` 就是 `func4(arr, 1, 13)` 返回的区间最大值。`je` 成立后，程序再走上面那两条边界检查，最后返回 1。

这里的返回值 456 是一个数组元素，不是下标。下一关 [phase5](../t06-phase5-chain/README.md) 会真正把输入当查表的下标，再把新下标累加起来。

[源码](solve.py) · [补充说明](../details/t05-phase4-arithmetic.md) · [上题](../t04-phase3-switch/README.md) · [实验目录](../README.md)
