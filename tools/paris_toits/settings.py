"""Locations are configured once, before importing the geometry pipeline."""

from pathlib import Path

PACKAGE = Path(__file__).resolve().parent
ROOT = PACKAGE.parents[1]
EAST_DATA = ROOT / ".work/paris-est/data"
base = ROOT / ".work/toits-paris"
original = base / "initial/assets/paris"
binary = ROOT / ".work/rivoli/roofer/bin/roofer"


def configure(args):
    global base, original, binary
    base = args.work.resolve()
    original = (
        args.original.resolve() if args.original else base / "initial/assets/paris"
    )
    binary = args.roofer.resolve()
    if (
        base == original
        or base.is_relative_to(original)
        or base.is_relative_to(ROOT / "assets")
    ):
        raise ValueError(
            "Work must be separate from the input map and installed assets"
        )
