# 新函数里的地址和跳转距离怎样算？

先确认要覆盖的入口和目标都在代码节的哪里：

```sh
nm materials/phase2.o | grep -E 'do_phase|kfSvKnbh'
```

```text
00000061 t kfSvKnbh
00000091 T do_phase
```

`do_phase` 从节内偏移 `0x91` 开始，脚本的 `start` 用的就是它。原有输出逻辑在 `kfSvKnbh` 里，`0x7e` 处开始执行 `push 0xc(%ebp)` 和 `puts` 的调用。因此新函数只要把字符串地址放入新帧的 `0xc(%ebp)`，再跳到 `0x7e`。

## 先取得运行时的地址基准

`patch.py` 的 `code` 从三个字节的序言开始，接着是：

```python
code += b"\xe8\x00\x00\x00\x00\x58"
code += b"\x05\x00\x00\x00\x00"
```

前五字节的 `e8` 是 `call`，位移暂时为零；`call` 会把后面那条 `pop %eax` 的地址（`start + 8`，即 `0x99`）压栈。下一组 `05` 是 `add $imm32,%eax`，它后面的四个零先留空。这样脚本不必知道代码会加载到哪个绝对地址，只要知道这块代码内部的相对位置。

后面依次读入旧帧指针和返回地址：

```python
code += b"\x8b\x55\x00"       # mov 0x0(%ebp),%edx
code += b"\x8b\x4d\x04"       # mov 0x4(%ebp),%ecx
```

再留出 16 字节，把这两个值复制进去，用 `mov %esp,%ebp` 让 `%ebp` 指向这块新区域，并把算好的地址写到它的 `0xc` 偏移。原函数的返回地址因此在原来的位置上继续有效。

## 两个偏移分别填什么

到 `jump_offset = start + len(code)` 时，脚本追加 `e9` 的四字节跳转。当前这次构建中这条指令从 `0xb4` 开始，所以代码先计算 `0x7e - (0xb4 + 5)`；`b4 + 5` 是跳转之后的 `0xb9`，结果是负的 0x3b，写成小端就是 `c5 ff ff ff`。到了运行时刻，执行完这条跳转，`%eip` 就回到 `0x7e`。

`string_offset = start + len(code)` 此时正好是 `0xb9`。脚本把这个偏移的学号 ASCII 字节和结尾零直接接到代码后。`add` 指令的立即数不是填这个绝对偏移，而是 `string_offset - (start + 8)`，因为 `%eax` 已经保存了 `0x99`。`struct.pack_into("<i", code, 10, ...)` 写入的正是 `05` 后面那四字节的占位区。

追加的学号是 11 个数字加一个零，共 12 字节；新函数从 `0x91` 到 `0xd5` 的空间足够。末尾没用到的字节由脚本写 `0x90`，所以代码节的大小保持 `0xd7` 不变，`puts` 的重定位也仍交给链接器处理。

[回到 Phase 2](../t02-text/README.md) · [源码](../t02-text/) · [实验目录](../README.md)
