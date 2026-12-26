# 少一个句点，比较在哪一步失败？

先找出 `phase_0` 拿来比较的那串字节：

```sh
objdump -s -j .rodata materials/bomb
```

```text
 804a1e0 41207465 7874206c 696e6520 69732061  A text line is a
 804a1f0 20736571 75656e63 65206f66 20415343   sequence of ASC
 804a200 49492063 68617261 63746572 732e0025  II characters..%
```

从 `0x804a1e0` 读到 `0x804a20e` 的零之前，共 46 个字符，最后一个是 `0x2e`（句点）。把输入行的末尾句点删掉，长度就变成 45。接下来要看 `strings_not_equal` 会不会注意到这个差别：

```asm
8049c68: push   0x8(%ebp)
8049c6b: call   8049c35 <string_length>
8049c73: mov    %eax,%ebx
8049c75: push   0xc(%ebp)
8049c78: call   8049c35 <string_length>
8049c80: cmp    %eax,%ebx
8049c82: je     8049c8b <strings_not_equal+0x2a>
8049c84: mov    $0x1,%eax
```

两个 `string_length` 调用分别量输入和常量。第一次的结果在 `%ebx`，第二次在 `%eax`；`cmp %eax,%ebx` 不相等时 `je` 不成立，`0x8049c84` 直接把 1 放进 `%eax`。**长度一不同就返回 1，后面的逐字节循环不会执行。**46 对 45 正好落在这里，所以删句点后立刻走失败分支。

长度相等时才会到 `0x8049c8b`，把两个指针放进局部变量，再逐字节比到零：

```asm
8049c99: mov    -0x8(%ebp),%eax
8049c9c: movzbl (%eax),%edx
...
8049ca5: cmp    %al,%dl
8049ca7: je     8049cb0 <strings_not_equal+0x4f>
...
8049cb8: mov    -0x8(%ebp),%eax
8049cbb: movzbl (%eax),%eax
8049cbe: test   %al,%al
8049cc0: jne    8049c99 <strings_not_equal+0x38>
8049cc2: mov    $0x0,%eax
```

字节不同返回 1，读到零返回 0。因此大小写、单词间的空格和最后的句点都属于比较内容；只差一个字符也会被第 5 行的长度检查或第 6 行的字节比较拦下。名字叫 `strings_not_equal`，所以它的 0 才是“相同”；`phase_0` 会把这个 0 转成自己返回的 1。

[源码](../t01-phase0-string/solve.py) · [实验目录](../README.md)
