"""Pont Maria Pacôme, crossing between the Combat and Louis Blanc basins.

Horizontal geometry © OpenStreetMap contributors (ODbL), way 1016396881.
IGN LiDAR HD, LHD_FXX_0653_6865, class 17, metres above 26.9 m IGN69.
The carriageway was missing in the bare-earth model. Keep the abutments,
soffit and road independent of the lower towpaths and water collision.
"""

import argparse
import hashlib
from pathlib import Path

import numpy as np
import shapely as sh
from paris_bridge_mesh import DARK, FACING, ROAD, TREAD, VERDIGRIS, Bridge, strip
from paris_halles_mesh import STONE, WARM

# U follows the carriageway, V the canal upstream. This skew crossing is
# not a rotation. Project each of the two axes independently.
CENTER = np.array([5716.7025, -2503.515])
FRAME = np.array([[0.72225266, 0.69162931], [0.49655532, -0.86800508]])
TILE = "5bdd6ce6acf97c9ad1b7bae95a3c4993eb77a0ec96c505c2f2aa56e0dab6080d"
DECK = 1016396881


def crown(u):
    return 24.83 - 0.0015 * u**2


def bridge(polygon):
    corners = np.array(polygon.exterior.coords)[[0, 14, 9, 8]]
    uv = (corners - CENTER) @ np.linalg.inv(FRAME)
    observed = [
        [-12.006, -11.058],
        [12.006, -10.923],
        [11.995, 10.923],
        [-11.995, 11.058],
    ]
    if not np.allclose(uv, observed, atol=0.002):
        raise ValueError("Unexpected skew or footprint at Pont Maria Pacôme")
    profile = [(u + 12, crown(u)) for u in range(-12, 13, 2)]
    g = Bridge("Maria Pacôme", (0, 0), (24, 0), 21.5, profile)
    # Bridge's lateral coordinate increases to the right, towards Combat.
    g.to_world = lambda p: (p - [12, 0]) * [1, -1] @ FRAME + CENTER
    g.deck(VERDIGRIS, 4.55, rail=DARK, style="cross", depth=0.64)
    # Narrow separator between the two roadways. Longitudinal steel
    # members stay above the navigable opening even at the bearings.
    g.edge(0, 24, lambda s: -1.6 - 0.035 * s, 0.57, -0.018, 0.095, FACING)
    for z in np.linspace(-10.28, 10.28, 8):
        g.edge(3.4, 20.6, z, 0.22, -0.94, -0.63, DARK)
        g.edge(3.4, 20.6, z, 0.43, -1.0, -0.93, VERDIGRIS)
    for a, b in ((0, 3.5), (20.5, 24)):
        strip(g, g.xs(a, b), -10.58, 10.58, 18.5, lambda x: g.h(x) - 0.62, WARM)
        strip(g, g.xs(a, b), -10.7, 10.7, 23.45, 23.59, STONE)
    # The uncut terrain slopes down near the four corners. Taper the ends
    # into the approaches, preserving the original ground on either bank.
    for start, direction in ((0, -1), (24, 1)):
        stations = sorted(start + direction * u for u in (0, 1.5, 2.5, 4))

        def slope(s, end=start):
            d = abs(s - end)
            return crown(12) - 0.038 * d - 0.022 * d * d

        strip(g, stations, -g.w, g.w, 21.6, slope, WARM, cap=ROAD)
        for l, r in ((-g.w, -6.2), (6.2, g.w)):
            strip(
                g,
                stations,
                l,
                r,
                lambda s: slope(s) - 0.012,
                lambda s, end=start: slope(s) + 0.145 * (1 - abs(s - end) / 4),
                TREAD,
            )
    return list(g.emit())


def audit(tile, pbf):
    """Recheck the deck against the actual returns. No LiDAR needed at run time."""
    import laspy
    from paris_bassins import Survey

    with tile.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != TILE:
            raise ValueError("Unexpected IGN LiDAR HD tile")
    survey = Survey()
    survey.apply_file(str(pbf), locations=True)
    bridge(survey.deck)
    xy = CENTER * [1, -1] + [647900, 6862100]
    with laspy.CopcReader.open(tile) as cloud:
        points = cloud.query(bounds=laspy.copc.Bounds(xy - 24, xy + 24))
    xz = np.column_stack(
        (np.asarray(points.x) - 647900, 6862100 - np.asarray(points.y))
    )
    keep = (np.asarray(points.classification) == 17) & sh.contains_xy(
        survey.deck, *xz.T
    )
    y = np.asarray(points.z)[keep] - 26.9
    u, v = ((xz[keep] - CENTER) @ np.linalg.inv(FRAME)).T
    lane = (abs(u) < 11.9) & (abs(v + 0.58 - 0.037 * u) < 1.2)
    residual = abs(crown(u[lane]) - y[lane])
    p50, p95 = np.percentile(residual, [50, 95])
    print(
        f"{len(y)} deck returns, {lane.sum()} on main lane, median {p50:.3f} m, p95 {p95:.3f} m"
    )
    if len(y) != 5400 or lane.sum() < 350 or p95 > 0.10:
        raise ValueError("Unexpected deck profile")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("tile", type=Path)
    cli.add_argument("pbf", type=Path)
    args = cli.parse_args()
    audit(args.tile, args.pbf)
