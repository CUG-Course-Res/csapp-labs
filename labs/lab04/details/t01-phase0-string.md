# 字符串比较

## 第一行从哪里来

`solve.py` 没有循环或输入参数，只有一次 `print`。它把已从只读数据中确定的字符串写到标准输出：

`A text line is a sequence of ASCII characters.`

[构建规则](../Makefile)把这行保存到 `build/t01-phase0.txt`。`PHASE_OUTPUTS` 按阶段列出七个文件，拼接后的 `build/phase0-6.txt` 以这一行开头。`print` 追加的换行用于分隔相邻阶段。

## 程序比较什么

[主程序](../materials/bomb.c) 用 `infile` 表示输入流，未指定文件名时读取标准输入。第一次 `read_line()` 的返回值存入 `char *input`，再传给 `phase_0(input)`。

阶段内的 `strings_not_equal` 比较输入与固定文本。大小写、单词间的空格和末尾句点都属于比较内容。例如去掉句点后，输入已结束，目标字符串却还有一个字符。比较相等时，阶段返回成功，主程序才调用 `phase_defused()`。

[源码](../t01-phase0-string/) · [实验目录](../README.md)
