# 2.1 函数里已经交换了，为什么回到 main 又变回去？

[原题](../实验三.pdf)要求比较两种传参方法。[main.c](main.c) 连续用同一对变量做两次实验。在服务器的 [Lab 03](../README.md) 目录用 GCC 13.3、`-m32 -O0 -fno-omit-frame-pointer` 构建，保留帧指针方便定位变量。

```sh
make -B build/t01-calls
./build/t01-calls
```

```text
inside value call: x=22 y=15
after value call:   a=15 b=22
after address call: a=22 b=15
```

第一行证明函数内部交换成功。第二行只能告诉我们 `main` 没看到变化。要区分“交换后恢复了原值”和“交换的是另外两个对象”，先找出 `main` 存放两个整数的位置，再跟踪谁写过那里。

```sh
objdump -M att -d --no-show-raw-insn build/t01-calls
```

以下分段摘录这次反汇编。先看 `main` 的初始化和第一次调用。

```asm
1235: movl   $0xf,-0x14(%ebp)
123c: movl   $0x16,-0x10(%ebp)
1243: mov    -0x10(%ebp),%edx
1246: mov    -0x14(%ebp),%eax
1249: sub    $0x8,%esp
124c: push   %edx
124d: push   %eax
124e: call   119d <swap_by_value>
```

AT&T 的源操作数在前。`$0xf` 是立即数 15，所以 `-0x14(%ebp)` 是 `a` 的位置，同理 `-0x10(%ebp)` 是 `b` 的位置。两条 `mov` 读出 22、15，先压入 `b` 的值，再压入 `a` 的值。`call` 再压入返回地址。进入函数后，`push %ebp` 保存旧帧指针，`mov %esp,%ebp` 建立新基准。

## 栈帧里哪两个位置发生了交换？

下表按地址从高到低列出两个函数建立栈帧后的关键位置，省略对齐空间。每列的偏移都相对该次调用自己的 `%ebp`。

| 栈帧位置 | swap_by_value | swap_by_address |
| --- | --- | --- |
| `0xc(%ebp)` | `y = 22` | `y = &b` |
| `0x8(%ebp)` | `x = 15` | `x = &a` |
| `0x4(%ebp)` | 返回地址 | 返回地址 |
| `(%ebp)` | 保存的调用者帧指针 | 保存的调用者帧指针 |
| `-0x4(%ebp)` | 保存的 `%ebx` | `temporary` |
| `-0xc(%ebp)` | `temporary` | 此处未用作交换变量 |

```asm
11ae: mov    0x8(%ebp),%edx
11b1: mov    %edx,-0xc(%ebp)
11b4: mov    0xc(%ebp),%edx
11b7: mov    %edx,0x8(%ebp)
11ba: mov    -0xc(%ebp),%edx
11bd: mov    %edx,0xc(%ebp)
```

每两条对应一行赋值。先把 15 暂存，再把 22 写进 `x`，最后把 15 写进 `y`。两次写回都落在本次调用的参数槽。返回后 `main` 从自己的两个负偏移处重新读取变量，所以第二行仍是 15、22。

## 第二次调用改变了哪一步？

```asm
1273: lea    -0x10(%ebp),%eax
1276: push   %eax
1277: lea    -0x14(%ebp),%eax
127a: push   %eax
127b: call   11e0 <swap_by_address>
```

`lea` 计算地址。这里压入的是 `&b` 和 `&a`。再看被调函数如何用这两个地址。

```asm
11f0: mov    0x8(%ebp),%eax
11f3: mov    (%eax),%eax
11f5: mov    %eax,-0x4(%ebp)
11f8: mov    0xc(%ebp),%eax
11fb: mov    (%eax),%edx
11fd: mov    0x8(%ebp),%eax
1200: mov    %edx,(%eax)
1202: mov    0xc(%ebp),%eax
1205: mov    -0x4(%ebp),%edx
1208: mov    %edx,(%eax)
```

`11f0` 取出 `&a`，`11f3` 才读出 15。到 `1200` 时，`%eax` 再次装着 `&a`，`(%eax)` 表示这个地址上的内存，所以 22 写回了 `main` 的 `a`。同理 `1208` 把暂存的 15 写回 `b`。C 两次都按值传参，第二次复制的指针仍指向原对象，这就解释了第三行。
