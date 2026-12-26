# 2.2 字符串从哪里复制到哪里？谁检查了长度？

[实验三第 2.2 题](../实验三.pdf)要求分析程序执行过程，指出漏洞并解释它对程序行为的影响。先沿着原题 `bug.c` 的正常调用观察：输入交给了谁，打印的是原字符串还是副本，复制前有没有检查目标容量？

在 SSH 仓库的 `labs/lab03` 目录，从老师的 PDF 中提取相关语句：

```sh
pdftotext -layout 实验三.pdf - | grep -E 'void outputs|char buffer|strcpy|printf.*buffer|int main\(int argc|outputs\(argv'
```

下面是 PDF 中匹配的源码行，顺序与题面一致：

```text
void outputs(char *str)
  char buffer[16];
  strcpy(buffer, str);
  printf(“%s\n”, buffer);
int main(int argc, char *argv[])
  outputs(argv[1]);
```

题面先写了 `outputs` 的定义，但执行从 `main` 开始。先看摘录的最后一行：

```c
outputs(argv[1]);
```

假设提供了一个普通的字符串参数 `abc`。`argv[1]` 指向它的首字符 `a`。调用 `outputs` 时，形参 `str` 得到的是这个地址的副本，三个字符还没有被复制。要找到真正复制字符串的地方，回到题面中的函数（将弯引号排为半角引号）：

```c
void outputs(char *str)
{
    char buffer[16];
    strcpy(buffer, str);
    printf("%s\n", buffer);
}
```

`char buffer[16];` 在本次函数调用中为局部数组留出 16 字节。此时有了两处不同的存储空间：`str` 指向原字符串，`buffer` 用来存放副本。

`strcpy(buffer, str);` 才开始复制。第一个参数是目标，第二个参数是源。按 `abc` 这个例子推算，`buffer[0]` 到 `buffer[2]` 依次收到三个字母，`buffer[3]` 收到字符串结束标记 `'\0'`，共占 4 字节。

接下来，`printf("%s\n", buffer);` 读取的是 `buffer`，不是 `str`。`%s` 从数组开头读到结束标记为止，不打印标记本身。因此按题面代码推导，屏幕上应显示 `abc`，随后换行。

**4 字节能放进 16 字节的数组，是我们算出来的。程序在哪里做了这个判断？** 回看数组声明和复制语句，两者之间没有长度检查。`strcpy` 只接收两个地址，并不知道目标容量是 16 字节。它以源字符串的结束标记为停止条件，而不是以目标数组的边界为停止条件。

这就是题面代码的问题：复制前没有确认[字符串内容连同结束标记能否全部放下](../details/t02-stack-and-control-flow.md)。如果所需空间超过数组容量，写入就会越界，可能破坏其他数据。越界写在 C 中属于未定义行为，不能从一个短字符串的正常表现推断其他输入也安全。
