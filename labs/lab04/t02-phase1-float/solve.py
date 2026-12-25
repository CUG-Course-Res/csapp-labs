#!/usr/bin/env python3
import struct


def phase1_input() -> str:
    """将阶段常量转换为双精度数，无需外部参数。

    返回低、高两个 32 位字的十进制文本，以空格分隔。
    """
    value = float(0x097684A1)
    # 按实验机的小端顺序读取同一组字节，不再做数值转换。
    double_bytes = struct.pack("<d", value)
    low_word, high_word = struct.unpack("<II", double_bytes)
    return f"{low_word} {high_word}"


print(phase1_input())
