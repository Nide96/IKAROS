"""Remove false road markings on pedestrian routes. See docs/v90/README.md."""

import argparse
from math import ceil, dist
from pathlib import Path

if __package__:
    from .paris_seuils89 import repair as thresholds
else:
    from paris_seuils89 import repair as thresholds

# Facade + outward unit vector. Kerb offsets interpolate the unbroken IKR1
# edge to either side. Do not mask the actual carriageway crossing the axis.
DOORS = (
    (3823.44, -1469.07, -0.164, 0.986, 3.42, 0.04, -5.05, 2.45),
    (3875.42, -1486.62, 0.988, 0.16, 8.12, -0.04, -2.04, 4.65),
    (3782.7, -1536.57, -0.976, -0.224, 4.81, -0.17, -4.25, 2.98),
    (3780.35, -1475.30, -0.185, 0.983, 2.21, -0.09, -3.32, 3.36),
    (4633.12, -789.55, 0.946, 0.324, 3.37, -0.045, -3.33, 3.26),
    (4504.58, -579.26, -0.929, -0.37, 2.83, 0.035, -3.10, 3.10),
    (4550.80, -560.58, 0.929, 0.37, 5.2, -0.03, -3.19, 3.19),
    (4688.0, -1582.2, -0.935, -0.355, 4.44, 0.042, -3.22, 3.21),
    (4891.94, -1502.7, 0.93, 0.37, 5.97, -0.03, -3.25, 3.35),
)

# Short contiguous strokes along OSM footways. Ends stay clear of junctions.
# These remove the centre and side stripes, not the street network or actors.
WALKS = (
    ((2859.04, -517.71), (2900.5, -495.99), 3.12),
    ((2900.5, -495.99), (2941.0, -476.66), 3.15),
    ((5525.15, -202.2), (5607.22, -200.94), 3.07),
    ((5607.22, -200.94), (5639.84, -208.09), 3.07),
    ((5556.13, -174.45), (5557.08, -230.6), 2.96),
    ((4515.51, -2342.33), (4521.89, -2363.41), 2.86),
    ((4589.35, -2332.14), (4590.41, -2344.94), 2.95),
    ((4590.41, -2344.94), (4589.8, -2351.07), 2.95),
    ((5659.15, -2262.82), (5716.96, -2275.01), 2.72),
    ((4690.15, -2018.5), (4707.72, -2012.53), 3.03),
    ((4707.72, -2012.53), (4727.75, -2006.30), 3.03),
    ((5385.3, -2181.99), (5399.04, -2188.06), 2.77),
)


def strokes():
    for a, b, width in WALKS:
        dx, dz = b[0] - a[0], b[1] - a[1]
        length = dist(a, b)
        count = ceil(length / 7)
        for k in range(count):
            # Leave a full blend width between strokes. At both ends the
            # patch extends just over half a raster cell beyond the path.
            u = k * length / count + (1.45 if not k else 0)
            yield (
                a[0] + u * dx / length,
                a[1] + u * dz / length,
                dx,
                dz,
                (k + 1) * length / count - u,
                0,
                -width,
                width,
            )


def repair(data):
    return thresholds(thresholds(data, DOORS, 3.8), strokes(), 2.0)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("--out", required=True, type=Path)
    args = cli.parse_args()
    patched = repair(args.source.read_bytes())
    if repair(patched) != patched:
        raise ValueError("Non-idempotent patch")
    args.out.write_bytes(patched)
