#!/usr/bin/env python3
"""Generate reproducible integer samples that exercise each SortRouter route."""

from __future__ import annotations

import argparse
import random
from pathlib import Path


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
    if f["distinct"] <= max(16, n // 100):
        return "02_equal_values", f
    if n - f["longest"] < 2 * (n.bit_length() - 1):
        return "03_insertion", f
    limit = (n - 1) // 4
    if f["equal_runs"] <= limit:
        return "04_three_way_quick", f
    if f["ascending_runs"] <= limit:
        return "05_natural_merge", f
    if f["descending_runs"] <= limit:
        return "06_reverse_natural_merge", f
    return "07_intro", f


def build_samples(n: int, rng: random.Random) -> dict[str, list[int]]:
    if not 128 <= n <= 2**31:
        raise ValueError("--count 必须在 128 到 2147483648 之间")

    ordered = sorted(rng.sample(range(-(2**31), 2**31), n))
    ready = ordered.copy()
    if rng.randrange(2):
        ready.reverse()

    keys = rng.sample(ordered, min(8, max(16, n // 100)))
    equal_values = [rng.choice(keys) for _ in range(n)]
    # Force both directions so Ready cannot take precedence over Eq.
    equal_values[:3] = [min(keys), max(keys), min(keys)]

    almost = ordered.copy()
    disorder = min(n // 4, 2 * (n.bit_length() - 1) - 1)
    almost[-disorder:] = reversed(almost[-disorder:])
    if rng.randrange(2):
        almost.reverse()

    # Five equal adjacent values per key keep equalRuns strictly below n/4.
    # More than eqLimit different keys prevents the earlier Eq branch.
    quick_keys = rng.sample(ordered, (n + 4) // 5)
    three_way = [key for key in quick_keys for _ in range(5)][:n]

    # Blocks of at least five (except the tail) keep run counts below n/4.
    # Disjoint value ranges make every boundary a descent.
    blocks = []
    start = 0
    while start < n:
        end = min(n, start + rng.randint(5, 12))
        blocks.append(ordered[start:end])
        start = end
    natural = [value for block in reversed(blocks) for value in block]
    reverse_natural = list(reversed(natural))

    intro = ordered.copy()
    for _ in range(100):
        rng.shuffle(intro)
        if route(intro)[0] == "07_intro":
            break
    else:
        raise RuntimeError("未能构造 Intro 样本，请更换随机种子")

    return {
        "01_ready": ready,
        "02_equal_values": equal_values,
        "03_insertion": almost,
        "04_three_way_quick": three_way,
        "05_natural_merge": natural,
        "06_reverse_natural_merge": reverse_natural,
        "07_intro": intro,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-n", "--count", type=int, default=10_000, help="每份数据的整数个数（默认 10000）")
    parser.add_argument("-o", "--output", type=Path, default=Path(__file__).resolve().parents[1] / "data", help="输出目录（默认项目 data 目录，路由页面直接读取）")
    parser.add_argument("--seed", type=int, default=20261218, help="随机种子（默认 20261218）")
    args = parser.parse_args()
    if not 128 <= args.count <= 2**31:
        parser.error("--count 必须在 128 到 2147483648 之间，以支持全部七种路由")

    samples = build_samples(args.count, random.Random(args.seed))
    validated = []
    for name, values in samples.items():
        actual, f = route(values)
        if len(values) != args.count or actual != name:
            raise RuntimeError(f"{name} 样本实际命中 {actual}，特征为 {f}")
        path = args.output / f"routing_{name}_n{args.count}_seed{args.seed}.txt"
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
