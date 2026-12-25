#!/usr/bin/env python3


def phase2_input() -> str:
    """从阶段给定的首项递推九个数，无需外部参数。

    返回按原顺序排列、以空格分隔的一行十进制整数。
    """
    values = [0x86]
    for index in range(1, 9):
        odd_step = 2 * index - 1
        values.append(values[-1] - odd_step)
    return " ".join(str(value) for value in values)


print(phase2_input())
