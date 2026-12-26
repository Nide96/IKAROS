"""Plan shared by the roof survey, geometry and pedestrian mask of Passage du Caire."""

# Endpoints in the Paris frame, LiDAR floor controls (station, level),
# limits of the low roof, and surveyed end planes (u, du/dv, outward sign).
ROUTES = {
    "caire": (
        (4330.22, -1213.59),
        (4405.99, -1244.96),
        [(0, 11.56), (25, 11.49), (53, 11.05), (73, 10.8), (82, 10.72)],
        (12.2, 76.4),
        [(-0.142, 0.041, -1), (82.057, 0.036, 1)],
    ),
    "denis": (
        (4353.38, -1223.14),
        (4523.64, -1160.18),
        [
            (0, 11.49),
            (8, 11.4),
            (30, 10.78),
            (64, 9.98),
            (86, 9.84),
            (144, 9.0),
            (171, 8.76),
            (181.53, 8.53),
        ],
        (3.9, 181.1),
        [],
    ),
    "foy": (
        (4397.29, -1241.27),
        (4414.2, -1204.05),
        [(0, 10.8), (18, 10.53), (41, 9.98)],
        (1.63, 40.5),
        [],
    ),
    "sud": (
        (4414.2, -1204.05),
        (4405.92, -1182.58),
        [(0, 9.98), (6, 10.03), (23, 10.19)],
        None,
        [(23, 0.006, 1)],
    ),
    "ouest": (
        (4353.94, -1202.18),
        (4360.78, -1220.21),
        [(0, 11.14), (10, 11.33), (19.28, 11.4)],
        (10.4, 17.55),
        [(0.034, -0.004, -1)],
    ),
    "est": (
        (4506.92, -1144.46),
        (4513.89, -1163.75),
        [(0, 8.42), (8, 8.68), (13, 8.76), (20.51, 8.76)],
        (7.85, 18.86),
        [(0.049, 0.007, -1)],
    ),
    "porche": (
        (4523.64, -1160.18),
        (4531.09, -1158.14),
        [(0, 8.53), (7.72, 8.16)],
        None,
        [(7.796, 0.026, 1)],
    ),
}

if __name__ == "__main__":
    import argparse
    import csv
    from math import atan2, dist
    from pathlib import Path
    import sys
    import numpy as np
    from paris_beaubourg_frame import Frame
    from paris_sentier90_survey import cloud

    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("tile", type=Path, help="IGN LHD 0652_6864 COPC")
    xy, y, ground = cloud(
        cli.parse_args().tile,
        "389ffbc56a34b99f8bbf97d29826192de800638739313575315f882e240847ad",
        [652210, 6863230],
        [652480, 6863410],
    )
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(
        [
            "axe",
            "distance_m",
            "retours",
            "sol_classe_2",
            "sol_median",
            "p20",
            "p65",
            "p90",
        ]
    )
    for name, (a, b, *_) in ROUTES.items():
        frame = Frame(*a, atan2(b[1] - a[1], b[0] - a[0]))
        u, v = frame.local(xy).T
        for t in range(-2, round(dist(a, b)) + 4, 2):
            sel = (abs(u - t) < 1) & (abs(v) < 0.65)
            if not np.any(sel):
                continue
            base = y[ground & sel]
            out.writerow(
                [
                    name,
                    t,
                    int(sel.sum()),
                    len(base),
                    round(np.median(base), 3) if len(base) else "",
                    *np.round(np.percentile(y[sel], [20, 65, 90]), 3),
                ]
            )
