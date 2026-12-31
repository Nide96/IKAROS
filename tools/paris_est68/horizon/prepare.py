from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from paris_est68.extract import read_laser

folder = Path(".work/phase16/horizon")
with ThreadPoolExecutor(3) as pool:
    list(
        pool.map(
            read_laser,
            [
                (Path(".work/toits-paris/lidar"), folder, (654, j))
                for j in (6866, 6867, 6859, 6858)
            ],
        )
    )
