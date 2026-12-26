# `.data` 节的位置怎样从 ELF 头读出来？

在 `labs/lab06` 运行：

```sh
python3 tools/inspect.py materials/phase1.o
```

输出中能读到 `.data` 这一行：

```text
   ...
   3 .data                            offset=0x60 size=0x164
   ...
```

`offset` 是节在文件中的起点，`size` 是节的长度；后面要用的 100 字节就落在这个范围里。这个工具只是调用 [elf32.py](../tools/elf32.py) 的 `Elf32`，把节头中的两个字段打印出来。

## ELF 头把节头表放在哪里？

直接看 [解析器](../tools/elf32.py) 的初始化代码：

```python
header = ELF_HEADER.unpack_from(data)
self.section_offset = header[6]
self.section_size = header[11]
self.section_count = header[12]
self.string_index = header[13]
```

ELF32 文件头的前 16 个字节是标识，后面依次是文件类型、机器、入口和几组表的位置。代码从 ELF 头取出节头表在文件中的起点、每条节头的长度、节的数量，以及节名字符串表的索引。解码前还检查了 `\x7fELF`、ELF32 和低端字节序，避免把别的文件当成目标对象。

接下来把每条节头读出来：

```python
self.sections = [
    SECTION_HEADER.unpack_from(
        data, self.section_offset + index * self.section_size
    )
    for index in range(self.section_count)
]
```

每一项是 40 字节的节头；第一个字段是节名在节名字符串表中的偏移。`names` 沿这个偏移读到零字节，就得到 `.data`、`.text` 这些名字。

## 按名字找到 `.data` 的偏移和长度

`section(".data")` 先在 `self.names` 中找到名字，再把对应节头的第 4、5 个 32 位字段返回：

```python
def section(self, name: str) -> tuple[int, int]:
    header = self.sections[self.section_index(name)]
    return header[4], header[5]
```

`0x60` 和 `0x164` 就是这样来的。`patch.py` 随后用 `data[offset:offset + size]` 复制出一份 `.data` 的 `bytearray`，对它做改动，再按同一位置写回。

## 偏移 `0x9a` 怎样落在文件里

`objdump` 在 `do_phase` 中给出的 `mov $0x9a,%eax` 和 `R_386_32 .data` 说明，链接后的字符串地址是 `.data + 0x9a`。文件里 `.data` 的起点是 0x60，所以字符串从 `0x60 + 0x9a = 0xfa` 开始。脚本用的 `start = 0x9A` 是节内偏移，不是文件偏移。从这里起覆盖 100 字节，结束在 `0xfa + 100 = 0x15e` 之前；它与 `cmp -l` 得到的 0-based 250 到 349 正好重合。

[回到 Phase 1](../t01-data/README.md) · [源码](../t01-data/) · [实验目录](../README.md)
