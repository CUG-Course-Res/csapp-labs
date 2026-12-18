# 实验六 程序的链接

本实验通过修改和链接可重定位目标文件 , 观察符号解析 , 重定位和 ELF 文件结构 .

## 实验内容

1. 分析静态数据对象对应的 ELF 数据节并完成 `phase1` .
2. 分析指令对应的 ELF 代码节并完成 `phase2` .
3. 使用 `readelf` , `objdump` 和链接器验证修改结果 .

## 实现文件

- [./Makefile](./Makefile) : 生成两个修改后的目标文件 .
- [./tools/patch_object.py](./tools/patch_object.py) : 解析 ELF32 节表 , 复制目标文件并修改指定节 .
- [./materials/](./materials/) : 原始 `main.o` , 各阶段 `phaseN.o` 和实验说明 .

## 运行

先传入自己的学号生成实验六的工作副本 :

```sh
make STUDENT_ID=<your-student-id>
make inspect
```

输出文件位于 [./build/](./build/) , 原始材料不会被原地修改 . `phase1` 只改变 `.data` 节中指定的字符串区域 , `phase2` 只改变 `.text` 节中的函数体和嵌入字符串 . `materials/*.o` 是实验的必要输入 , 必须保留并纳入版本控制 .

## 阅读入口

- [../../docs/lab06.md](../../docs/lab06.md) : 说明 ELF 解析 , 节内修改和重定位调用 .
- [./实验六.pdf](./实验六.pdf) : 本班实验范围和原始要求 .
