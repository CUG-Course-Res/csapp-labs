# lab06 实现说明

## 题目对应

本实验要求修改可重定位目标文件中的静态数据和指令 , 再使用链接器观察 ELF 结构和结果 . 实现文件是 [../labs/lab06/tools/patch_object.py](../labs/lab06/tools/patch_object.py) , 原始输入位于 [../labs/lab06/materials/](../labs/lab06/materials/) .

## 输入 -> 处理 -> 输出

- 原始 `phase1.o` -> 解析 ELF32 头和节头表 -> 定位 `.data` -> 替换指定字符串区域 -> 生成 `build/phase1.patch.o` .
- 原始 `phase2.o` -> 定位 `.text` -> 写入新的函数体和学号字符串 -> 生成 `build/phase2.patch.o` .
- 原始目标文件和生成副本 -> 使用 `readelf` , `objdump` 和链接器 -> 检查节范围 , 重定位和机器指令 .

脚本只复制后修改 , 不会原地覆盖 `materials/*.o` . `phase1` 只改变 `.data` 节 , `phase2` 只改变 `.text` 节 . 这是为了让修改范围可以通过字节差分和反汇编检查 .

## 运行

```sh
make STUDENT_ID=<your-student-id>
make inspect
objdump -d -Mintel build/phase2.patch.o
```

`STUDENT_ID` 只是示例参数 , 使用时应替换为自己的学号 . 生成的目标文件是学习和后续链接的工作副本 , 不是对原始材料的替换 .
