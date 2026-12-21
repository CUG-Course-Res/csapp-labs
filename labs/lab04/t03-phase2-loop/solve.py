#!/usr/bin/env python3
"""Return the nine values produced by the phase2 recurrence."""


def phase2_input() -> str:
    values = [0x86]
    for index in range(1, 9):
        values.append(values[-1] - 2 * index + 1)
    return " ".join(str(value) for value in values)


print(phase2_input())
