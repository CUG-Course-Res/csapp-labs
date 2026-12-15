# 实验二 数据的存储与运算

本实验观察不同类型数据在机器中的编码 , 存储 , 转换与运算 , 并练习使用反汇编和调试工具分析程序行为 .

## 实验内容

1. 结合反汇编解释有符号数 , 无符号数和浮点数的输出结果 .
2. 分析整数和浮点数之间转换时的机器数变化 .
3. 结合 `mov` 和 `lea` 指令观察数组元素地址与数据读取 .
4. 只使用题目规定的运算符实现 `bitAnd` 和 `isLessOrEqual` .

## 实现文件

- [./Makefile](./Makefile) : 编译两个示例程序 .
- [./src/data_repr.c](./src/data_repr.c) : 输出有符号数 , 无符号数 , 浮点数和位模式 .
- [./src/bit_ops.c](./src/bit_ops.c) : 实现 `bitAnd` 和 `isLessOrEqual` , 并运行边界样例 .

## 运行

```sh
make
./build/data_repr
./build/bit_ops
```

`data_repr` 使用 `memcpy` 观察浮点数的位模式 , 避免把对象表示直接当作不安全的指针转换 . `bit_ops` 中的样例用于检查正数 , 负数和符号边界 .

## 阅读入口

- [../../docs/lab02.md](../../docs/lab02.md) : 从机器数和类型转换进入代码 .
- [./实验二.pdf](./实验二.pdf) : 原始实验要求 .
