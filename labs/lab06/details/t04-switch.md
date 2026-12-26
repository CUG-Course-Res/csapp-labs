# 跳转表表项怎样对应到目标数字？

## 先从分支里的 `movb` 找到候选地址

在 `labs/lab06` 用 `objdump -M att -dr materials/phase4.o` 找到写 `-0x9(%ebp)` 的指令。`0xfa` 处的 `movb $0x32,-0x9(%ebp)` 写字符 `2`，`0x10c` 处的 `movb $0x31,-0x9(%ebp)` 写字符 `1`。其余字符的候选分支地址也能从相同位置读出：

| 数字字符 | 0 | 1 | 2 | 6 | 8 | 9 |
| --- | --- | --- | --- | --- | --- | --- |
| 分支偏移 | `0x106` | `0x10c` | `0xfa` | `0xca` | `0x76` | `0x91` |

`patch.py` 把这张表写成 `targets` 字典；键是字符本身的编码（`ord("1")` 等），不是十进制数字 1 的数值。

## 一个表项占四字节，位置怎样算？

`patch_switch_table` 把 `.rodata` 复制成 `table`，用 `zip(cookie, output)` 逐对取字符。`cookie = b"SNXGJTCFP"`，`output = b"191220086"`；两串都是 9 个字节。第 `character` 个字母的序号是 `character - ord("A")`，每个表项四字节，表从节内 4 开始，所以：

```text
table_offset = 4 + (character - ord("A")) * 4
```

以 `S` 和 `1` 为例，`S` 的序号为 `83 - 65 = 18`，`4 + 18 × 4 = 76 = 0x4c`。`targets["1"]` 是 `0x10c`；`struct.pack_into("<I", table, 0x4c, 0x10c)` 就把原来指向别处的四字节表项换成分支 `0x10c`。`X` 和 `G` 都要输出 `2`，所以它们的表项都写 `0xfa`。

九轮结束后，脚本执行 `data[offset:offset + size] = table`。其他节没有变，分支里的指令仍从这里读取输入字母对应的表项；改变的是它最终进入哪段写字符的代码。

[回到 Phase 4](../t04-switch/README.md) · [源码](../t04-switch/) · [实验目录](../README.md)
