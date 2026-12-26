# 七条空记录怎样从 ELF 的重定位表里找回来？

在 `labs/lab06` 先数一遍：

```sh
readelf -r materials/phase5.o | grep -c R_386_NONE
```

输出是 `7`。接着看 [elf32.py](../tools/elf32.py) 中 `restore_empty_relocations` 怎样读 `.rel.text`：

```python
records = [
    REL_ENTRY.unpack_from(self.data, offset + record * entry_size)
    for record in range(size // entry_size)
]
empty = [
    record for record, (_, info) in enumerate(records) if info == 0
]
```

`REL_ENTRY` 是两个 32 位字段的结构，共 8 字节。第一条是字段的位置偏移 `r_offset`，第二条是 `r_info`：符号索引和重定位类型一起打包在里面。`info == 0` 就表示这一条还没填；脚本把它们的序号放进 `empty`，并检查数量正好是 7。

## 符号索引从哪里读

符号表是 `.symtab`，它的节头第 6 个字段（`sh_link`）指向相伴的字符串表。`symbols()` 先按这个名字找到 `.symtab`，读出字符串表的节数据，再逐个扫描 16 字节的符号表项：

```python
for symbol_index in range(size // SYMBOL.size):
    values = SYMBOL.unpack_from(self.data, offset + symbol_index * SYMBOL.size)
    name_offset = values[0]
    if name_offset:
        name = self.c_string(strings, name_offset)
        result.setdefault(name, symbol_index)
```

`name_offset` 为零的项没有名字，直接跳过；其余项从字符串表里取名字。`setdefault` 只保留该名字第一次出现的索引。脚本按 `empty` 中已经找出的序号顺序，配对 phase 5 的七组 `(relocation, symbol_name, relocation_type)`，例如 `0x110` 配 `transform_code` 和 `R_386_PC32`。

## 写回两个 32 位字段

对每一组，`symbols()` 给出 `symbol_index`，脚本计算：

```python
info = (symbol_index << 8) | relocation_type
REL_ENTRY.pack_into(
    self.data, offset + record_index * entry_size, relocation, info
)
```

`relocation` 是字段在 `.text` 中的偏移。`R_386_32` 的类型号是 1，`R_386_PC32` 是 2：前者向链接器要绝对地址 `S+A`，后者要相对距离 `S+A-P`。`record_index` 是这条记录在 `.rel.text` 数组里的原始序号，所以写入地址是 `offset + record_index * 8`，而不是“第四条记录就在 `offset+3*8`”。七条都写完后才由链接器计算它们并生成最终程序。

[回到 Phase 5](../t05-relocation/README.md) · [附件版本说明](materials.md) · [源码](../t05-relocation/) · [实验目录](../README.md)
