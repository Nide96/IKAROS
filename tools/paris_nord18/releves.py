"""Rasterize the six northern IGN LiDAR HD tiles (Lambert-93, NGF)."""

import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from paris_est68.extract import read_laser

lidar, out = map(Path, sys.argv[1:])
out.mkdir(exist_ok=True, parents=True)
with ThreadPoolExecutor(4) as pool:
    list(pool.map(read_laser, [(lidar, out, (i, 6867)) for i in range(649, 655)]))
