"""Compare raw PNGs from two 'paris_visual stability' runs at the same size."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image

SITES = ("rivoli", "chatelet", "louvre", "seine", "toits")


def metrics(folder, site):
    def frame(suffix):
        with Image.open(folder / f"{site}-{suffix}.png") as im:
            return np.asarray(im, dtype=np.int16)[..., :3]

    frames = np.stack([frame(i) for i in range(5)])
    changes = np.abs(np.diff(frames, axis=0))
    still = (frame("hold") != frames[-1]).any(axis=2)
    return (
        frames.shape,
        changes.mean(),
        (changes.max(axis=3) > 16).mean() * 100,
        still.sum(),
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    args = parser.parse_args()
    print("site        abs RGB 0..255    max channel >16 (%)    changed at rest (px)")
    for site in SITES:
        shape, a, b, hold = metrics(args.before, site)
        other, c, d, repeat = metrics(args.after, site)
        if shape != other:
            raise ValueError(f"{site}: {shape} vs {other}")
        print(
            f"{site:10}  {a:.4f}  {c:.4f}       {b:6.3f} {d:6.3f}"
            f"             {hold:6} {repeat:6}"
        )


if __name__ == "__main__":
    main()
