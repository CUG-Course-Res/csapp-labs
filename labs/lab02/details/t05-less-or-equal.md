# 用符号位判断大小

## 分别取出符号和差值

`is_less_or_equal(x, y)` 判断 `x <= y`，真返回 1，假返回 0。先将两个参数转为 `unsigned ux`、`unsigned uy`，使右移补零，加法按无符号位宽回绕。

1. 用 `sizeof(int) * CHAR_BIT - 1` 得到最高位下标，本题为 31。分别右移 `ux`、`uy` 得到 `sign_x`、`sign_y`，负数对应 1。
2. 将两个符号位异或，保存为 `different_signs`。异号时为 1，同号时为 0。
3. 计算 `difference = uy + (~ux + 1u)`，即无符号的 `y - x`。取最高位再异或 1，得到 `difference_nonnegative`。这一计算每次都执行，但异号时不采用它。

## 用两个开关选择结果

`different_signs & sign_x` 只在异号时保留 `sign_x`；`(different_signs ^ 1u) & difference_nonnegative` 只在同号时保留差值判断。将两项按位或，再转为 `int` 返回。

例如 `x = INT_MIN`、`y = INT_MAX` 时，模差为 `0xffffffff`，若只看差值会误判。此时异号开关为 1，第一项保留 `sign_x = 1`，第二项被清零。若两数相等，模差为 0，同号分支返回 1。

## 遍历样例

`main` 逐行从 `cases[i][0]` 和 `cases[i][1]` 取出 `x`、`y`。五组输入为 `(4,5)`、`(5,4)`、`(INT_MIN,INT_MAX)`、`(INT_MAX,INT_MIN)`、`(-1,0)`，结果依次为 1、0、1、0、1。退出码只复查前两组。

[源码](../t05-less-or-equal/) · [实验目录](../README.md)
