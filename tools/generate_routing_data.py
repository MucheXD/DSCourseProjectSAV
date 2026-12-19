#!/usr/bin/env python3

# Example
# python3 tools/generate_routing_data.py --count 20000 --seed 42
# python3 tools/generate_routing_data.py -n 10000 --seed 123 -o routing-samples

"""Generate reproducible integer samples for seven SortRouter targets.

Files use target names (e.g. R05_natural_merge_N4096_S20261218.txt).
Earlier routes may intercept samples; stderr reports these cases and stdout
shows actual routes. Existing files are never overwritten.
"""

from __future__ import annotations

import argparse
import random
import sys
from math import isqrt, log2
from pathlib import Path


def eq_limit(n: int) -> int:
    """Inclusive Eq key limit; Ready handles empty and singleton inputs first."""
    return 16 if n < 2 else max(16, int(n / log2(n)))


def features(values: list[int]) -> dict[str, int | bool]:
    n = len(values)
    ascending_runs = descending_runs = equal_runs = 1
    up = down = 0
    longest = 1 if n else 0
    longest_start = 0
    longest_descending = False
    for i in range(1, n):
        if values[i] < values[i - 1]:
            ascending_runs += 1
            up = i
        elif values[i] > values[i - 1]:
            descending_runs += 1
            down = i
        if values[i] != values[i - 1]:
            equal_runs += 1
        start = min(up, down)
        length = i + 1 - start
        if length > longest or (length == longest and up == start):
            longest = length
            longest_start = start
            longest_descending = down < up
    return {
        "n": n,
        "ascending_runs": ascending_runs,
        "descending_runs": descending_runs,
        "equal_runs": equal_runs,
        "longest": longest,
        "longest_start": longest_start,
        "longest_descending": longest_descending,
        "distinct": len(set(values)),
    }


def route(values: list[int]) -> tuple[str, dict[str, int | bool]]:
    f = features(values)
    n = len(values)
    if f["longest"] == n:
        return "01_ready", f
    if n - f["longest"] < 2 * (n.bit_length() - 1):
        return "02_insertion", f
    if f["distinct"] <= eq_limit(n):
        return "03_equal_values", f
    limit = isqrt(n - 1)
    if f["equal_runs"] <= limit:
        return "04_three_way_quick", f
    if f["ascending_runs"] <= limit:
        return "05_natural_merge", f
    if f["descending_runs"] <= limit:
        return "06_reverse_natural_merge", f
    return "07_intro", f


def build_samples(n: int, rng: random.Random) -> dict[str, list[int]]:
    if n <= 0:
        raise ValueError("--count 必须为正整数")

    ordered = sorted(rng.sample(range(-(2**31), 2**31), n))
    ready = ordered.copy()
    if rng.randrange(2):
        ready.reverse()

    # Alternate low/high halves so even
    # across rounds no monotone run exceeds two elements.
    keys = sorted(rng.sample(ordered, min(8, n)))
    mid = (len(keys) + 1) // 2
    cycle = keys.copy()
    cycle[::2], cycle[1::2] = keys[:mid], keys[mid:]
    equal_values = [cycle[i % len(cycle)] for i in range(n)]
    # Preserve the random stream for the other six seeded samples.
    for _ in range(n):
        rng.choice(keys)

    almost = ordered.copy()
    disorder = min(n // 4, 2 * (n.bit_length() - 1) - 1)
    almost[-disorder:] = reversed(almost[-disorder:])
    if rng.randrange(2):
        almost.reverse()

    runs = max(1, isqrt(n - 1))
    # Alternate low and high keys to avoid a monotone prefix.
    keys = ordered[:runs]
    keys[::2], keys[1::2] = keys[:(runs + 1) // 2], keys[(runs + 1) // 2:][::-1]
    three_way = [keys[i * runs // n] for i in range(n)]

    # Reverse the order of balanced ascending blocks, preserving their contents.
    blocks = [ordered[i * n // runs:(i + 1) * n // runs] for i in range(runs)]
    natural = [value for block in reversed(blocks) for value in block]
    reverse_natural = list(reversed(natural))

    intro = ordered.copy()
    for _ in range(100):
        rng.shuffle(intro)
        if n <= 16 or route(intro)[0] == "07_intro":
            break
    else:
        raise RuntimeError("未能构造 Intro 样本，请更换随机种子")

    return {
        "01_ready": ready,
        "02_insertion": almost,
        "03_equal_values": equal_values,
        "04_three_way_quick": three_way,
        "05_natural_merge": natural,
        "06_reverse_natural_merge": reverse_natural,
        "07_intro": intro,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-n", "--count", type=int, default=4096, help="每份数据的整数个数（默认 4096）")
    parser.add_argument("-o", "--output", type=Path, default=Path(__file__).resolve().parents[1] / "data", help="输出目录（默认项目 data 目录，路由页面直接读取）")
    parser.add_argument("--seed", type=int, default=20261218, help="随机种子（默认 20261218）")
    args = parser.parse_args()
    if args.count <= 0:
        parser.error("--count 必须为正整数")

    runs = isqrt(args.count - 1)
    threshold = eq_limit(args.count)
    samples = build_samples(args.count, random.Random(args.seed))
    validated = []
    for name, values in samples.items():
        actual, f = route(values)
        expected = name
        if name == "04_three_way_quick" and runs <= threshold:
            expected = "03_equal_values"
        if args.count <= 16 and name in ("05_natural_merge", "06_reverse_natural_merge", "07_intro"):
            expected = "03_equal_values"
        if args.count <= 16 and runs <= threshold:
            if f["longest"] == args.count:
                expected = "01_ready"
            elif args.count - f["longest"] < 2 * (args.count.bit_length() - 1):
                expected = "02_insertion"
        if len(values) != args.count or actual != expected:
            raise RuntimeError(f"{name} 样本实际命中 {actual}，特征为 {f}")
        if actual != name:
            print(f"警告：{name} 会被 {actual} 提前截获（isqrt(n-1)={runs}，"
                  f"不同值阈值={threshold}），仍按目标算法生成。", file=sys.stderr)
        path = args.output / f"R{name}_N{args.count}_S{args.seed}.txt"
        if path.exists():
            parser.error(f"输出文件已存在，请选择其他输出目录或种子：{path}")
        validated.append((path, values, actual, f))

    args.output.mkdir(parents=True, exist_ok=True)
    for path, values, actual, f in validated:
        with path.open("x", encoding="ascii") as output:
            output.write(" ".join(map(str, values)) + "\n")
        print(f"{path}: n={len(values)}, route={actual}, distinct={f['distinct']}, "
              f"longest={f['longest']}, asc={f['ascending_runs']}, "
              f"desc={f['descending_runs']}, equal={f['equal_runs']}")


if __name__ == "__main__":
    main()
