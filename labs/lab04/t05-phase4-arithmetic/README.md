# phase4：递归调用返回的值代表什么？

这是[二进制炸弹实验说明](../materials/题目_二进制逆向工程.pdf)里的阶段 4（递归调用和栈）。

phase3 的 `Halfway there!` 之后，`main` 读入下一行，在 `80493bb: call 80496c7 <phase_4>` 把它的地址交给第四关。返回值非零时它会打印 `"So you got that one.  Try this one."`（地址 `0x804a12c`）。这一关还是读两个整数，但读完之后不再直接比一个数，而是先把一个 36 项的数组复制到栈上，再把数组和这两个整数交给另一个函数 `func4`。

```sh
objdump -M att --no-show-raw-insn --disassemble=phase_4 materials/bomb
```

## 先把数组复制到栈上

开头这一段使用 `rep movsl`：

```asm
 80496d3: lea    -0xac(%ebp),%eax
 80496d9: mov    $0x804a240,%ebx
 80496de: mov    $0x24,%edx
 80496e3: mov    %eax,%edi
 80496e5: mov    %ebx,%esi
 80496e7: mov    %edx,%ecx
 80496e9: rep movsl %ds:(%esi),%es:(%edi)
```

`rep movsl` 重复执行 `movsl`：从 `%esi` 指向的地址读一个四字节整数，写到 `%edi` 指向的地址，然后两个指针都向高地址走 4 字节；重复次数来自 `%ecx`。这里源地址是 `0x804a240`，目标地址是 `-0xac(%ebp)`，次数 `0x24` 是 36，所以栈上从 `-0xac(%ebp)` 开始得到 36 个 `int`，也就是后面的 `arr[0]` 到 `arr[35]`。用 GDB 读原数组：

```gdb
x/36dw 0x804a240
```

完整结果里，和本题判断有关的几项是：下标 0 的 498、下标 3 的 456、下标 14 的 490、下标 15 的 508、下标 19 的 502、下标 24 的 474；其余元素都小于 456。456 只出现在 `arr[3]`。

接着程序读两个整数：

```asm
 80496eb: lea    -0xb4(%ebp),%eax
 80496f1: push   %eax
 80496f2: lea    -0xb0(%ebp),%eax
 80496f8: push   %eax
 80496f9: push   $0x804a20f
 80496fe: push   0x8(%ebp)
 8049701: call   80490d0 <__isoc99_sscanf@plt>
 8049706: add    $0x10,%esp
 8049709: mov    %eax,-0x1c(%ebp)
 804970c: cmpl   $0x2,-0x1c(%ebp)
 8049710: je     8049721 <phase_4+0x5a>
 8049712: call   8049ec9 <explode_bomb>
```

格式串仍是 `0x804a20f` 处的 `"%d %d"`。按照压栈顺序，第一个整数写进 `-0xb0(%ebp)`，第二个写进 `-0xb4(%ebp)`；分别记作 `x` 和 `y`。`sscanf` 必须成功填入两项，否则就会调用 `explode_bomb`。

接下来是把三个实参送给 `func4` 的地方：

```asm
 8049721: mov    -0xb4(%ebp),%edx
 8049727: mov    -0xb0(%ebp),%eax
 8049730: push   %edx
 8049731: push   %eax
 8049732: lea    -0xac(%ebp),%eax
 8049738: push   %eax
 8049739: call   8049654 <func4>
 8049741: cmp    $0x1c8,%eax
 8049746: je     8049757 <phase_4+0x90>
 8049748: call   8049ec9 <explode_bomb>
```

压栈顺序从右到左：先压 `y`（`-0xb4`），再压 `x`（`-0xb0`），最后压数组起始地址。所以这次调用是 `func4(arr, x, y)`。返回值在 `%eax` 中，与 `0x1c8`（十进制 456）比较；不是 456 就爆炸，相等才进入后面的检查。现在要去读 `func4` 到底返回了什么。

## func4 返回的是闭区间里的最大值

```sh
objdump -M att --no-show-raw-insn --disassemble=func4 materials/bomb
```

三个形参分别放在 `0x8(%ebp)`（数组地址）、`0xc(%ebp)`（左边界 `left`）和 `0x10(%ebp)`（右边界 `right`）。函数的开头算出中点：

```asm
 804965a: mov    0xc(%ebp),%edx
 804965d: mov    0x10(%ebp),%eax
 8049660: add    %edx,%eax
 8049662: mov    %eax,%edx
 8049664: shr    $0x1f,%edx
 8049667: add    %edx,%eax
 8049669: sar    $1,%eax
 804966b: mov    %eax,-0xc(%ebp)
```

`mov 0xc` 和 `mov 0x10` 把 `left`、`right` 取进寄存器，`add` 得到 `left + right`。`shr $0x1f` 取最高位的符号位，`add` 后再 `sar $1` 是有符号除以 2，结果存到 `-0xc(%ebp)` 作为 `mid`。本题的边界非负，所以看到的就是 `mid = (left + right) / 2`。

接着判断是否已经缩到只有一个元素：

```asm
 804966e: mov    0xc(%ebp),%eax
 8049671: cmp    0x10(%ebp),%eax
 8049674: jl     8049689 <func4+0x35>
 8049676: mov    0x10(%ebp),%eax
 8049679: lea    0x0(,%eax,4),%edx
 8049680: mov    0x8(%ebp),%eax
 8049683: add    %edx,%eax
 8049685: mov    (%eax),%eax
 8049687: jmp    80496c5 <func4+0x71>
```

`cmp 0x10(%ebp),%eax` 之后 `jl` 在 `left < right` 时跳到递归部分；否则走下面几条：把 `right` 放进 `%eax`，`lea (,%eax,4)` 算出 `right * 4`，加上数组基址，`mov (%eax),%eax` 取出这个地址上的值，也就是返回 `arr[right]`。左右的边界相等时，它就是区间里唯一元素的值。

`left < right` 时，程序把区间分成两半，各递归一次：

```asm
 8049689: sub    $0x4,%esp
 804968c: push   -0xc(%ebp)
 804968f: push   0xc(%ebp)
 8049692: push   0x8(%ebp)
 8049695: call   8049654 <func4>
 804969d: mov    %eax,-0x10(%ebp)
 80496a0: mov    -0xc(%ebp),%eax
 80496a3: add    $0x1,%eax
 80496a6: sub    $0x4,%esp
 80496a9: push   0x10(%ebp)
 80496ac: push   %eax
 80496ad: push   0x8(%ebp)
 80496b0: call   8049654 <func4>
 80496b8: mov    %eax,-0x14(%ebp)
 80496bb: mov    -0x14(%ebp),%eax
 80496be: cmp    %eax,-0x10(%ebp)
 80496c1: cmovge -0x10(%ebp),%eax
```

第一组三个 `push` 送入 `arr`、`left`、`mid`，递归结果存在 `-0x10(%ebp)`。接着 `mid + 1` 进入 `%eax`，第二组 `push` 送入 `arr`、`mid + 1`、`right`，结果存在 `-0x14(%ebp)`。最后 `mov -0x14(%ebp),%eax` 先把第二个返回值放进 `%eax`，`cmp %eax,-0x10(%ebp)` 比较两个返回值；如果第一个大于等于第二个，`cmovge -0x10(%ebp),%eax` 就用第一个值替换 `%eax`。所以合并出来的是两段里较大的那个。

把它写成式子：

```text
func4(arr, left, right):
    mid = (left + right) / 2
    if left >= right: return arr[right]
    return max(func4(arr, left, mid), func4(arr, mid + 1, right))
```

**它返回的是闭区间 `[left, right]` 里的最大值，是数组元素的值，不是下标。** 456 这个返回值来自 `arr[3]` 的内容，而不是说下标 3 之外还可以写什么。

## 怎样的区间能让最大值刚好是 456

要让 `func4(arr, x, y)` 返回 456，区间得包含 `arr[3] = 456`，又不能再包含任何比 456 大的元素。上面从数组看到的更大元素里，`arr[0]=498` 在左边，`arr[14]=490` 在右边。所以一开始可能满足的区间只有：

```text
x ∈ {1, 2, 3}，  y ∈ {3, 4, ..., 13}
```

`phase_4` 在第一次比较通过后还有两条检查，把范围进一步收紧。第一条看左边界：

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

`test %eax,%eax` 看的是 `x` 是否为 0（或负数）；`jle` 在 `x <= 0` 时跳过这段。否则它把 `x-1` 和 `y` 传给 `func4(arr, x-1, y)`：返回值若不是 456（`jne 8049797`），就继续；返回值仍是 456 时反而要爆炸。这是因为 `x=2` 或 `3` 时，左边界再减一后区间仍包含 `arr[3]`，最大值仍是 456，程序据此拒绝它。`x=1` 时减到 0，区间新加入 `arr[0]=498`，最大值变成 498，反而能通过。所以左边界只能是 1。

右边界也有一段同样的检查：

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

`0x22` 是十进制 34。`y <= 34` 时它会调用 `func4(arr, x, y+1)`：若结果仍是 456，就在 `0x80497cc` 爆炸；否则跳到 `0x80497d8` 返回成功。对 `y < 13`，右边界加一后仍包含 `arr[3]`，最大值仍是 456，会被拒绝；`y=13` 时加一得到 14，`arr[14]=490` 进入区间，最大值变成 490，才通过。两条检查合起来，把区间定成了唯一的：

```text
1 13
```

到这一步答案已经推出来，[phase4 的解题脚本](solve.py) 只是把这两个边界存成一行。用原程序试这一行，应在 phase4 通过后看到 `So you got that one.  Try this one.`；把 `1 13` 换成 `1 12` 或 `2 13`，在相应的边界检查里就会打印 `BOOM!!!`。

GDB 能在调用前后给出直接证据：`0x8049721` 处刚读完两个数，`x/wd $ebp-0xb0` 和 `x/wd $ebp-0xb4` 分别是 1、13；`0x8049741` 处的 `%eax` 是 `func4(arr,1,13)` 的返回值 456，所以紧接着的 `je` 会成立。下一关 [phase5](../t06-phase5-chain/README.md) 会把输入当成查表的下标，再用读出的新下标继续查下去。

[源码](solve.py) · [补充说明](../details/t05-phase4-arithmetic.md) · [上一关 phase3](../t04-phase3-switch/README.md) · [下一关 phase5](../t06-phase5-chain/README.md) · [实验目录](../README.md)
