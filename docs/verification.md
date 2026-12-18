# 验证记录

## 已完成

以下记录来自远端 `zelong_sun_231` . 该环境是 64 位 Ubuntu x86-64 , 但 `gcc -m32` 可以生成并运行 ELF32 程序 , 且 `gdb` , `objdump` 和 `readelf` 均可用 .

- lab01 : 使用 `gcc -m32` 重建三个程序 . `swap` , `float_error` 和小规模 `matrix` 均运行成功 .
- lab02 : 使用 `gcc -m32` 重建两个程序 . 数据表示输出和位运算边界样例均运行成功 .
- lab03 : 使用 `gcc -m32` 重建三个程序 . GDB 确认 `buffer` 到返回地址的偏移为 28 字节 , 修正后的 `hack` 已实际跳转到 `hacker` .
- lab04 : 生成 `phase0` 至 `phase3` 的输入 , 在提供的 32 位 `bomb` 上运行 . 四个阶段均输出对应的 defused 信息 .
- lab05 : 根据用户号生成实际 cookie `0x6a64d17e` , 生成 `smoke` 和 `fizz` 输入 , 在提供的 32 位 `bufbomb` 上均输出 `VALID` 和 `NICE JOB!` .
- lab06 : 使用学号生成 `phase1` 和 `phase2` ELF32 修改副本 , 与 `main.o` 使用 `gcc -m32 -no-pie` 链接并运行成功 , 均输出学号 .
- Markdown : 使用 `/Users/zelong/Desktop/acm-oj-new/project-docs/formatting/md-format.pl` 检查仓库 Markdown .

## 未覆盖范围

以下内容不属于当前仓库已经实现并验证的范围 :

- lab04 的 `phase4` 至 `phase6` .
- lab05 的 `bang` , `rumble` 以及后续选做级别 .
- lab06 的 `phase3` 至 `phase6` .

这些阶段需要额外的二进制分析和 ELF 修改 , 不能因为当前阶段的 `make check` 通过就视为完成 .

## 学习时的判断标准

读者不应只看 `make check` 是否通过 . 每个实验至少还应回答 :

1. 输入为什么具有这个格式 .
2. 代码或工具修改了哪一层数据 .
3. 输出如何对应 C 语言 , 汇编 , 栈帧或 ELF 结构 .
4. 哪些结论依赖具体编译器 , ABI , 地址和运行环境 .
