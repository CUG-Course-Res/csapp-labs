# 验证记录

## 已完成

- lab01 : 三个 C 程序完成编译 . `swap` 和 `float_error` 完成运行检查 , `matrix` 使用小规模矩阵完成冒烟运行 .
- lab02 : 两个 C 程序完成编译和运行检查 , 覆盖数据表示输出以及位运算边界样例 .
- lab03 : `calls` , `bug` 和 `hack` 完成编译 . `calls` 和普通字符串输入完成运行检查 .
- lab04 : `solve_phases.py` 完成 Python 语法检查 , Makefile 输出检查和阶段结果断言 .
- lab05 : `make_exploits.py` 完成 Python 语法检查 , 输入长度检查和关键地址字节检查 .
- lab06 : `patch_object.py` 完成 Python 语法检查 , `phase1` 和 `phase2` 输出生成 , 只修改目标节的字节差分检查以及 `objdump` 反汇编检查 .
- Markdown : 使用 `/Users/zelong/Desktop/acm-oj-new/project-docs/formatting/md-format.pl` 检查仓库 Markdown .

## 尚需目标环境复核

当前 Mac 是 ARM macOS . 以下内容不能仅凭本机编译或静态检查视为完成 :

- lab03 的 32 位栈帧和返回地址覆盖 .
- lab04 的原始 32 位 `bomb` 最终运行 .
- lab05 的 `bufbomb` 关卡最终运行 .
- lab06 生成目标文件与 `main.o` 的最终 32 位链接和运行 .

建议在 `zelong_sun_231` 上使用 GCC 的 32 位兼容能力 , GDB , `objdump` 和 `readelf` 逐项复核 . 验证时应保留原始材料 , 把所有生成物放在 `build/` 中 , 不把构建产物加入 Git .

## 学习时的判断标准

读者不应只看 `make check` 是否通过 . 每个实验至少还应回答 :

1. 输入为什么具有这个格式 .
2. 代码或工具修改了哪一层数据 .
3. 输出如何对应 C 语言 , 汇编 , 栈帧或 ELF 结构 .
4. 哪些结论依赖具体编译器 , ABI , 地址和运行环境 .
