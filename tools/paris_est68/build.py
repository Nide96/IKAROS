"""Build the Paris 0.68 east overlay locally, after galeriefpv.ikh."""

import sys
import time
from pathlib import Path

from paris_est68.existing import active, adjacent
from paris_est68.ground import build
from paris_est68.houses import build_houses
from paris_est68.trees import build_trees


def main(work, folder):
    start = time.monotonic()
    patch, old = active()
    rows = list(adjacent(old))
    ground = build(work, patch, rows, folder)
    occupied = build_houses(folder, patch, rows, ground)
    build_trees(work / "paris-est/data", patch, rows, ground, occupied)
    patch.save(folder / "assembled.ikh")
    print("Elapsed", round(time.monotonic() - start, 1), flush=True)


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:3]))
