"""Compare street clearances before and after the market, using docs/v82/sonde.cpp."""

import argparse
import json
import math
import subprocess
from collections import Counter
from itertools import pairwise
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def segments():
    roads = json.loads((ROOT / "tools/paris_sentier.json").read_text())["roads"]
    for way, name, _, line in roads:
        for a, b in pairwise(line):
            n = math.ceil(math.dist(a, b) / 4.5)
            for i in range(n):
                yield (
                    way,
                    name,
                    [x + (y - x) * (i + j) / n for j in [0, 1] for x, y in zip(a, b)],
                )


def probe(exe, rows):
    data = "".join(
        " ".join(map(str, [i, *q, 0])) + "\n" for i, (_, _, q) in enumerate(rows)
    )
    run = subprocess.run(
        [exe.resolve()],
        cwd=ROOT,
        input=data,
        text=True,
        capture_output=True,
        check=True,
    )
    records = {
        int(s[1]): int(s[3])
        for line in run.stdout.splitlines()
        if (s := line.split()) and s[0] == "probe"
    }
    if set(records) != set(range(len(rows))):
        raise ValueError("Survey incomplete")
    return records


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("before", type=Path)
    cli.add_argument("after", type=Path)
    cli.add_argument("--json", type=Path)
    args = cli.parse_args()
    rows = list(segments())
    old = probe(args.before, rows)
    new = probe(args.after, rows)
    diff = Counter()
    for i, (_, name, points) in enumerate(rows):
        if new[i] & ~old[i]:
            print("New contact", name, points, old[i], new[i])
            diff[name] += 1
    print(
        len(rows),
        "segments,",
        len(rows) * 6,
        "volumes,",
        sum(diff.values()),
        "sections with a new contact.",
    )
    print(
        "Existing contacts",
        sum(v.bit_count() for v in old.values()),
        "→",
        sum(v.bit_count() for v in new.values()),
    )
    if args.json:
        records = [
            [way, name, [round(x, 2) for x in points], old[i], new[i]]
            for i, (way, name, points) in enumerate(rows)
            if old[i] or new[i]
        ]
        args.json.write_text(json.dumps(records, ensure_ascii=False, indent=1) + "\n")
    if diff:
        raise SystemExit(1)
