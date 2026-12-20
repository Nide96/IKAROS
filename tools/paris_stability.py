"""Compare raw PNGs from 'paris_visual stability', 'roads' or 'poursuite' runs."""

import argparse
import csv
from pathlib import Path

import numpy as np
from PIL import Image

SITES = ("rivoli", "chatelet", "louvre", "seine", "toits")
ROADS = (
    "iena-road",
    "rivoli-wet",
    "louvre-road",
    "chatelet-road",
    "perth-road",
    "perth-wet",
)


def excursions(frames):
    """Count a peak or dip only if it differs from *both* adjacent frames.

    Monotone changes during a pan are ignored. Very thin moving silhouettes
    can still count, so compare matching trajectories and resolutions only.
    """
    a, b, c = frames[:-2], frames[1:-1], frames[2:]
    beyond = np.maximum(b - np.maximum(a, c), np.minimum(a, c) - b)
    return (beyond.max(axis=3) > 10).mean() * 100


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
        excursions(frames),
    )


def compare_variants(before, without_taa, after, output, sites=SITES + ROADS):
    """Keep contrast next to transient counts. A blurry frame can score well on its own."""
    records = []
    for site in sites:
        reference = None
        for variant, folder in (("old", before), ("off", without_taa), ("new", after)):
            shape, change, moving, still, rate = metrics(folder, site)
            if reference is not None and reference != shape:
                raise ValueError(f"{site}: {reference} vs {shape}")
            reference = shape
            with Image.open(folder / f"{site}-4.png") as im:
                luma = np.asarray(im.convert("L"), dtype=np.float32)
            gradient = sum(np.abs(np.diff(luma, axis=i)).mean() for i in (0, 1)) / 2
            records.append((
                site, variant, shape[2], shape[1], f"{rate:.6f}", still,
                f"{gradient:.5f}", f"{change:.5f}", f"{moving:.6f}",
            ))
    with output.open("w", newline="", encoding="utf-8") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow((
            "site", "variant", "width", "height", "peak_dip_10_pct", "rest_changed_pixels",
            "mean_luma_gradient", "mean_abs_change_rgb", "change_16_pct",
        ))
        writer.writerows(records)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument(
        "--roads", action="store_true", help="compare the six road sequences"
    )
    mode.add_argument(
        "--variants", nargs=2, type=Path, metavar=("WITHOUT_TAA", "CSV"),
        help="compare all eleven sites, also using captures made with IKAROS_TAA=0",
    )
    mode.add_argument(
        "--poursuite", nargs=2, type=Path, metavar=("WITHOUT_TAA", "CSV"),
        help="compare the Panthéon chase sequence, including captures with IKAROS_TAA=0",
    )
    args = parser.parse_args()
    if args.poursuite:
        off, output = args.poursuite
        compare_variants(args.before, off, args.after, output, ("poursuite",))
        return
    if args.variants:
        compare_variants(args.before, args.variants[0], args.after, args.variants[1])
        return
    print(
        "site            abs RGB 0..255   change >16 (%)     peak/dip >10 (%)    changed at rest (px)"
    )
    for site in ROADS if args.roads else SITES:
        shape, a, b, hold, e = metrics(args.before, site)
        other, c, d, repeat, f = metrics(args.after, site)
        if shape != other:
            raise ValueError(f"{site}: {shape} vs {other}")
        print(
            f"{site:14}  {a:.4f}  {c:.4f}    {b:6.3f} {d:6.3f}"
            f"      {e:6.3f} {f:6.3f}       {hold:6} {repeat:6}"
        )


if __name__ == "__main__":
    main()
