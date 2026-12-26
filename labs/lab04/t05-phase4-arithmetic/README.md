# phase4（扩展）递归调用返回的值代表什么？

phase4 是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 4（递归调用和栈）。它把一个 36 个整数的数组作为参数，交给一个递归函数 `func4`；`func4` 返回的是某个区间的最大值。本关要求这个最大值等于 456，并且左右各多取一个元素时最大值不能还是 456。下面的地址、数据、寄存器和运行结果来自 2026-12-26 在 SSH 服务器上对 `materials/bomb` 的复核。

## 把数组和边界交给 func4

phase4 先把 `0x804a240` 处的 36 个整数复制到栈上的局部数组 `-0xac(%ebp)`：

```asm
80496d3: lea    -0xac(%ebp),%eax
80496d9: mov    $0x804a240,%ebx
80496de: mov    $0x24,%edx
80496e3: mov    %eax,%edi
80496e5: mov    %ebx,%esi
80496e7: mov    %edx,%ecx
80496e9: rep movsl %ds:(%esi),%es:(%edi)
```

`rep movsl` 重复 `%ecx` 次，每次从 `%esi` 复制一个四字节单元到 `%edi`。`0x24` 就是 36，所以局部数组的 `arr[0]` 到 `arr[35]` 依次是原表里的 36 个 `int`。用 GDB 查看这份数据：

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

下一段用 `sscanf` 读入两个整数，格式仍是 `0x804a20f` 处的 `"%d %d"`，目标变量是 `-0xb0(%ebp)` 和 `-0xb4(%ebp)`：

```asm
80496f9: push   $0x804a20f
80496fe: push   0x8(%ebp)
8049701: call   80490d0 <__isoc99_sscanf@plt>
8049706: add    $0x10,%esp
8049709: mov    %eax,-0x1c(%ebp)
804970c: cmpl   $0x2,-0x1c(%ebp)
8049710: je     8049721 <phase_4+0x5a>
8049712: call   8049ec9 <explode_bomb>
```

返回项数必须是 2。把第一个数记作 `x`，位于 `-0xb0(%ebp)`；第二个数记作 `y`，位于 `-0xb4(%ebp)`。调用 `func4` 时三个实参从右向左压栈：

```asm
8049721: mov    -0xb4(%ebp),%edx
8049727: mov    -0xb0(%ebp),%eax
8049730: push   %edx
8049731: push   %eax
8049732: lea    -0xac(%ebp),%eax
8049738: push   %eax
8049739: call   8049654 <func4>
804973e: add    $0x10,%esp
8049741: cmp    $0x1c8,%eax
8049746: je     8049757 <phase_4+0x90>
8049748: call   8049ec9 <explode_bomb>
```

因此这次调用是 `func4(arr, x, y)`。返回值在 `%eax` 中，紧接着与 `0x1c8`（十进制 456）比较；不是 456 就调用 `explode_bomb` 并返回 0，相等才进入后面的边界检查。

## func4 返回的是区间最大值

```sh
objdump -M att --no-show-raw-insn --disassemble=func4 materials/bomb
```

```asm
08049654 <func4>:
 8049654: push   %ebp
 8049655: mov    %esp,%ebp
 8049657: sub    $0x18,%esp
 804965a: mov    0xc(%ebp),%edx
 804965d: mov    0x10(%ebp),%eax
 8049660: add    %edx,%eax
 8049662: mov    %eax,%edx
 8049664: shr    $0x1f,%edx
 8049667: add    %edx,%eax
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
 8049687: jmp    80496c5 <func4+0x71>
 8049689: sub    $0x4,%esp
 804968c: push   -0xc(%ebp)
 804968f: push   0xc(%ebp)
 8049692: push   0x8(%ebp)
 8049695: call   8049654 <func4>
 804969a: add    $0x10,%esp
 804969d: mov    %eax,-0x10(%ebp)
 80496a0: mov    -0xc(%ebp),%eax
 80496a3: add    $0x1,%eax
 80496a6: sub    $0x4,%esp
 80496a9: push   0x10(%ebp)
 80496ac: push   %eax
 80496ad: push   0x8(%ebp)
 80496b0: call   8049654 <func4>
 80496b5: add    $0x10,%esp
 80496b8: mov    %eax,-0x14(%ebp)
 80496bb: mov    -0x14(%ebp),%eax
 80496be: cmp    %eax,-0x10(%ebp)
 80496c1: cmovge -0x10(%ebp),%eax
 80496c5: leave
 80496c6: ret
```

三个形参分别是：

- `0x8(%ebp)`：数组首地址；
- `0xc(%ebp)`：左边界 `left`；
- `0x10(%ebp)`：右边界 `right`。

`0x804965a`–`0x804966b` 计算 `mid = (left + right) / 2`。这里用符号位修正再算术右移实现有符号除以 2；本题的所有下标都非负，所以就是整数除法的向下取整。随后 `mov 0xc(%ebp),%eax; cmp 0x10(%ebp),%eax; jl` 判断 `left < right`：

- 若 `left >= right`，`0x8049676` 取 `0x10(%ebp)` 作为下标，算出 `arr + right*4` 的地址，返回其中的数。对本题进入递归的区间来说，这就是只剩一个元素时返回该元素。
- 若 `left < right`，先以 `(arr, left, mid)` 递归，返回值暂存于 `-0x10(%ebp)`；再以 `(arr, mid+1, right)` 递归，返回值存于 `-0x14(%ebp)`。最后 `mov -0x14(%ebp),%eax; cmp %eax,-0x10(%ebp); cmovge -0x10(%ebp),%eax`：如果第一个值大于等于第二个值，就用第一个值替换 `%eax`，否则保留第二个值。

`cmovge` 只在条件成立时移动，不改变指令流。这两次递归和一次条件移动合起来就是：把区间分成两半，各自求最大值，返回两者中较大的。**`func4` 返回的是数组元素的值，不是下标。**本题返回 456，并不表示 456 是数组下标；数组下标只有 0 到 35。

## 456 要求怎样的区间

从上面的数组就能看到，数值 456 只在 `arr[3]`。大于 456 的元素包括 `arr[0] = 498`、`arr[14] = 490`、`arr[15] = 508` 等。要让 `func4(arr, x, y)` 返回 456，区间必须包含下标 3，同时不能包含任何大于 456 的项。根据数组的分布，包含 456 而最大值仍为 456 的区间只能是：

```text
x ∈ {1, 2, 3},   y ∈ {3, 4, ..., 13}
```

区间再往左一步或往右一步，就可能包含更大的数。`phase_4` 在第一次比较通过后正好又检查了这两件事：

```asm
8049757: mov    -0xb0(%ebp),%eax
804975d: test   %eax,%eax
804975f: jle    8049797 <phase_4+0xd0>
8049761: mov    -0xb4(%ebp),%eax
8049767: mov    -0xb0(%ebp),%edx
804976d: sub    $0x1,%edx
8049770: sub    $0x4,%esp
8049773: push   %eax
8049774: push   %edx
8049775: lea    -0xac(%ebp),%eax
804977b: push   %eax
804977c: call   8049654 <func4>
8049784: cmp    $0x1c8,%eax
8049789: jne    8049797 <phase_4+0xd0>
804978b: call   8049ec9 <explode_bomb>
```

这一段是：如果 `x > 0`，就再调用 `func4(arr, x-1, y)`。它的返回值若不是 456，`jne` 成立，跳到 `0x8049797` 继续；若仍是 456，就调用 `explode_bomb`。这一检查排除 `x = 2` 或 `3`：把左边界各减一后区间仍含下标 3，最大值仍是 456。`x = 1` 时左边界减到 0，区间会包含 `arr[0] = 498`，最大值变成 498，反而能通过。

对右边界也有一段相同的检查：

```asm
8049797: mov    -0xb4(%ebp),%eax
804979d: cmp    $0x22,%eax
80497a0: jg     80497d8 <phase_4+0x111>
80497a2: mov    -0xb4(%ebp),%eax
80497a8: lea    0x1(%eax),%edx
80497ab: mov    -0xb0(%ebp),%eax
80497b1: sub    $0x4,%esp
80497b4: push   %edx
80497b5: push   %eax
80497b6: lea    -0xac(%ebp),%eax
80497bc: push   %eax
80497bd: call   8049654 <func4>
80497c5: cmp    $0x1c8,%eax
80497ca: jne    80497d8 <phase_4+0x111>
80497cc: call   8049ec9 <explode_bomb>
```

`0x22` 是十进制 34。若 `y <= 34`，就调用 `func4(arr, x, y+1)`；若结果还是 456 就爆炸，否则跳到 `0x80497d8` 返回成功。对 `y <= 12`，右边界加一以后仍包含 456 且没有更大的数，返回值仍为 456，因此会被拒绝；`y = 13` 时右边界加一到 14，区间新加入 `arr[14] = 490`，最大值变成 490，于是通过。`y = 34` 的上界判断与给出的答案无冲突。

把这两条检查合起来，左端只能是 1，右端只能是 13。答案就是：

```text
1 13
```

[phase4 的解题脚本](solve.py)直接打印这两个边界，并不在 Python 中执行递归；本次在 `0 ≤ x, y ≤ 35` 的范围内逐个运行原程序，只有 `(1, 13)` 产生 phase4 的成功消息。

## 用原程序验证

```sh
cd labs/lab04
make -B build/phase0-6.txt
./materials/bomb build/phase0-6.txt
```

第五行是本题的输入。phase4 通过后 `main` 打印 `So you got that one.  Try this one.`；把第五行换成 `1 12` 或 `2 13` 时，该消息不再出现，而是在 phase4 的比较处打印 `BOOM!!!`，后面两阶段仍继续运行。

## 在 GDB 中查看输入和返回值

在 `sscanf` 返回之后、`func4` 返回之后各设一个断点：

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

关键输出：

```text
Breakpoint 1, 0x08049721 in phase_4 ()
0xffffda48:	1
0xffffda44:	13
Breakpoint 2, 0x08049741 in phase_4 ()
$1 = 456
```

第一处断点确认 `x = 1`、`y = 13` 已经写入两个局部变量；第二处断点停在 `cmp $0x1c8,%eax` 之前，`%eax = 456` 就是 `func4(arr, 1, 13)` 返回的区间最大值。之后的 `je` 会成立并进入上面分析的两条边界检查，最后返回 1。

[源码](solve.py) · [配套的简短说明](../details/t05-phase4-arithmetic.md) · [上题](../t04-phase3-switch/README.md) · [实验目录](../README.md)
