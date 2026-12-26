"""Assemble the three independent Paris overlays after vincentbis."""

import argparse
from pathlib import Path

if __package__:
    from .paris_quartiers89 import assemble
else:
    from paris_quartiers89 import assemble

NAMES = ("louvrebis", "innocentsbis", "verdunbis")

if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("paths", nargs=3, type=Path, metavar=NAMES)
    cli.add_argument("--out", type=Path, required=True)
    args = cli.parse_args()
    assemble(args.paths, args.out, NAMES, 54088)
