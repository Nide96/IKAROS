"""Notre-Dame-de-la-Croix. Dimensions in metres along the nave, from place de Ménilmontant."""

import json
import re
from math import cos, pi, sin, tau
from pathlib import Path

import numpy as np
import shapely as sh
from paris_halles import ROOT, Overlay
from paris_halles_mesh import FAR, IRON, LIME, MID, STONE, WARM, Mesh
from paris_onze_eglises.build import components
from paris_onze_eglises.churches import (
    CREAM,
    DARK,
    SIGNS,
    STAINED,
    apsis,
    arc,
    arch,
    column,
    cross,
    crown,
    disc,
    frustum,
    louver,
    nave,
    panel_door,
    rose,
    side,
    tympanum,
    west,
)

FLIGHTS = [
    (-36, -30, 31.76, 34.1, 21),
    (-27.9, -21.6, 34.1, 36.57, 15),
    (-13, -10, 36.57, 37.93, 9),
    (-6.3, -3.3, 37.93, 39.32, 9),
]


def foundation(patch):
    """Lower only the old LiDAR ramp underneath the solid stair flights."""
    import zlib

    from paris_architecture import VERTEX

    idx = 54700
    path, offset, n, size, bounds = patch.ground[idx]
    assert path.name == "belleville.ikh" and n == 3368
    with path.open("rb") as f:
        f.seek(offset)
        q = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(n, 3).copy()
    mat = np.array([[0.93674, -0.35002], [0.35002, 0.93674]])
    xyz = q["p"]
    # Repeated positions are moved by the same function, keeping seams closed.
    along, side = (
        (xyz[:, :, ::2].astype(float) - [7124, -1234]) @ np.linalg.inv(mat)
    ).transpose(2, 0, 1)
    fade = (
        np.clip((12.03 - np.abs(side)) / 0.8, 0, 1)
        * np.clip((along + 37) / 2, 0, 1)
        * np.clip((3.5 - along) / 2, 0, 1)
    )
    assert np.all(
        fade[
            (xyz[:, :, 0] == bounds[0])
            | (xyz[:, :, 0] == bounds[3])
            | (xyz[:, :, 2] == bounds[2])
            | (xyz[:, :, 2] == bounds[5])
        ]
        == 0
    )
    xyz[:, :, 1] -= 0.88 * fade
    # Verify the full width of every tread by projecting the clipped ground
    # triangles. A point sample misses the worst overlap on steep transitions.
    import shapely as sh

    poly = sh.polygons(np.stack([along, side], axis=-1))
    tree = sh.STRtree(poly)
    limit = 10
    for a, b, lo, hi, nsteps in FLIGHTS:
        for i in range(nsteps):
            start = a + i * (b - a) / nsteps
            h = lo + (hi - lo) * (i + 1) / nsteps
            box = sh.box(start, -11.48, start + (b - a) / nsteps, 11.48)
            for k in tree.query(box, predicate="intersects"):
                pv = sh.get_coordinates(poly[k])[:3]
                gradient = np.linalg.solve(np.c_[pv, np.ones(3)], xyz[k, :, 1])
                pts = sh.get_coordinates(sh.intersection(box, poly[k]))
                limit = min(limit, h - np.max(np.c_[pts, np.ones(len(pts))] @ gradient))
    print("Minimum tread clearance", limit)
    assert limit > 0.035
    patch.recut.add(idx)
    patch.replace(idx, n, size, 0, 0, q)


def steps(g):
    # Breaks in slope from the median longitudinal IGN profile.
    for a, b, lo, hi, n in FLIGHTS:
        w = 11.6 if a < -15 else 12.05
        for i in range(n):
            x = a + (b - a) * i / n
            h = lo + (hi - lo) * (i + 1) / n
            g.box(x, -w, x + (b - a) / n, w, lo - 1.6, h, WARM, cap=CREAM)
            g.beam(
                (x - 0.01, -w, h - 0.032), (x - 0.01, w, h - 0.032), 0.056, LIME, MID
            )
        for u in (-w, 0, w):
            for x, h in ((a, lo), (b, hi), ((a + b) / 2, (lo + hi) / 2)):
                g.post((x, u), 0.058, h - 0.14, h + 0.94, IRON, MID)
            g.beam((a, u, lo + 0.94), (b, u, hi + 0.94), 0.077, IRON, MID)
    for a, b, h in [
        (-30, -27.9, 34.1),
        (-21.6, -13, 36.57),
        (-10, -6.3, 37.93),
        (-3.3, 1.3, 39.32),
    ]:
        g.box(a, -12.05, b, 12.05, 29, h, STONE, cap=LIME)
    for sign in SIGNS:
        for a, b, y, t in [
            (-36, -30, 31.76, 34.1),
            (-30, -27.9, 34.1, 34.1),
            (-27.9, -21.6, 34.1, 36.57),
            (-21.6, -13, 36.57, 36.57),
            (-13, -3.3, 36.57, 39.32),
            (-3.3, 1.3, 39.32, 39.32),
        ]:
            v = 12.28 * sign
            g.beam(
                (a, v, y + 0.37), (b, v, t + 0.37), 0.68, STONE, FAR, 1.02, ends=True
            )
            g.beam((a, v, y + 0.89), (b, v, t + 0.89), 0.79, LIME, FAR, 0.16, ends=True)
            g.box(
                a - 0.47,
                v - 0.48,
                a + 0.47,
                v + 0.48,
                y - 1.4,
                y + 1.16,
                CREAM,
                cap=WARM,
            )


def facade(g):
    g.box(0.09, -6.68, 12.09, 6.68, 29.4, 68.3, CREAM)
    for u, r, top, x in [
        (0, 2.52, 44.38, 0.09),
        (-9.43, 1.46, 43.33, 1.38),
        (9.43, 1.46, 43.33, 1.38),
    ]:
        f = west(x)
        panel_door(g, f, u, 39.32, top, r)
        for k in range(4):
            radius = r + k * 0.34
            arc(
                g,
                f,
                u,
                top,
                radius,
                0.287,
                0.24 + k * 0.2,
                LIME if k % 2 else WARM,
                FAR,
                24,
            )
            for s in SIGNS:
                column(
                    g, x - 0.21 - k * 0.2, u + s * radius, 39.32, top, 0.157, MID, 0, 10
                )
        if u:
            rose(g, f, u, 48.1, 1.24, 8)
    f = west(0.09)
    for s in SIGNS:
        z = s * 5.73
        g.box(-0.65, z - 0.92, 0.25, z + 0.92, 39.26, 65.2, STONE)
        g.post((-0.75, z), 0.32, 39.33, 65.22, LIME, FAR)
        crown(g, -0.45, z, 65.2, 70.35, 0.76)
        g.box(
            1.38,
            min(s * 6.60, s * 12.7),
            7.4,
            max(s * 6.60, s * 12.7),
            30,
            53.35,
            STONE,
        )
        g.tri(
            (1.38, s * 6.6, 53.35),
            (1.38, s * 12.7, 53.35),
            (1.38, s * 6.6, 58.8),
            CREAM,
        )
        g.beam((1.32, s * 6.6, 58.82), (1.32, s * 12.77, 53.37), 0.41, LIME, FAR)
        for z1 in (s * 12.37, s * 7.01):
            g.post((1.28, z1), 0.38, 34, 53.71, LIME, FAR)
            crown(g, 1.28, z1, 53.4, 57.21, 0.65)
        # Round end chapels on the rue Julien-Lacroix and rue d'Eupatoria.
        v = s * 12.48
        g.post((6.4, v), 3.49, 30, 51.57, STONE, FAR, 16)
        g.post((6.4, v), 3.62, 51.36, 51.86, LIME, FAR, 16)
        frustum(g, (6.4, v), 3.63, 0.18, 51.85, 53.15, WARM, FAR, 16)
        for dx in (-1.38, 1.38):
            arch(
                g, side(v + s * 3.44), 6.4 + dx, 41.4, 48.86, 1.1, STAINED, divisions=2
            )
    for h in (49.0, 49.52, 66.62):
        g.box(-1.06, -6.81, 1.36, 6.81, h, h + 0.27, LIME, bottom=True)
    arch(g, f, 0, 50.05, 57.68, 4.32, DARK, divisions=1, frame=False)
    for k in range(3):
        arc(
            g,
            f,
            0,
            57.68,
            4.22 + 0.25 * k,
            0.19,
            0.3 + k * 0.16,
            CREAM if k % 2 else WARM,
            FAR,
            28,
        )
    rose(g, west(-0.16), 0, 57.31, 3.54)
    for i in range(-3, 4):
        arch(g, west(-0.13), i * 1.065, 50.1, 52.26, 0.396, STAINED, divisions=1)
    tympanum(g, west(-0.32), 62.94, 6.45, 4.95, 0.38)
    rose(g, west(-0.85), 0, 64.68, 0.78, 8)


def clocher(g):
    # The bell chamber has one high opening divided by a stone mullion.
    x = 6
    g.box(0.39, -5.61, 11.61, 5.61, 65.02, 84.05, CREAM)
    for h, w, d in [
        (67.65, 5.95, 0.36),
        (68.25, 5.86, 0.18),
        (82.25, 5.84, 0.22),
        (83.67, 6.07, 0.42),
        (84.24, 5.89, 0.38),
    ]:
        g.box(x - w, -w, x + w, w, h, h + d, LIME, bottom=True)
    for dx in SIGNS:
        for dz in SIGNS:
            xx, zz = x + 5.11 * dx, 5.11 * dz
            g.post((xx, zz), 1.01, 65.1, 83.95, STONE, FAR)
            for y in (67.62, 69.0, 81.8, 84.1):
                g.post((xx, zz), 1.13, y, y + 0.39, LIME, MID)
            crown(g, xx, zz, 84.01, 90.68, 1.04)
            for offset in (-0.68, 0.68):
                column(g, xx + dx * 0.79, zz + offset, 69.28, 82.04, 0.154, MID, 0, 8)
    for nx, nz in ((1, 0), (-1, 0), (0, 1), (0, -1)):

        def f(u, h, d=0, nx=nx, nz=nz):
            return x + nx * (5.61 + d) + nz * u, nz * (5.61 + d) - nx * u, h

        louver(g, f, 0, 69, 80.99, 2.77)
        for k in range(3):
            arc(
                g,
                f,
                0,
                78.22,
                2.81 + k * 0.254,
                0.212,
                0.31 + k * 0.15,
                LIME if k % 2 else WARM,
                FAR,
                24,
            )
        for u in (-3.29, -2.91, 0, 2.91, 3.29):
            g.beam(f(u, 68.69, 0.36), f(u, 78.35, 0.36), 0.38, LIME, FAR)
            for y in (69.12, 77.79):
                g.beam(
                    f(u - 0.22, y, 0.41),
                    f(u + 0.22, y, 0.41),
                    0.63,
                    STONE,
                    MID,
                    0.51,
                    True,
                )
        for u in (-1.39, 1.39):
            arc(g, f, u, 77.45, 1.36, 0.18, 0.34, CREAM, FAR, 18)
        rose(g, lambda u, h, d=0, f=f: f(u, h, d + 0.213), 0, 79.48, 0.683, 8)
        for i in range(-5, 6):
            u = i * 0.839
            g.beam(f(u, 82.45, 0.17), f(u, 83.68, 0.42), 0.25, LIME, MID, 0.53, True)
            if i < 5:
                arc(g, f, u + 0.42, 83.03, 0.389, 0.137, 0.37, STONE, MID, 9)
    # Eight gabled dormers set into the flared masonry skirt.
    for i in range(8):
        a = tau * i / 8

        def spoke(u, h, d=0, a=a):
            r = 5.75 - (h - 84.8) * 0.227 + d
            return x + cos(a) * r - sin(a) * u, sin(a) * r + cos(a) * u, h

        for sign in SIGNS:
            u = sign * 1.63
            g.tri(
                spoke(u, 84.78, 0.44),
                spoke(0, 84.78, 0.44),
                spoke(0, 91.46, 0.44),
                CREAM,
            )
            g.beam(spoke(u, 84.8, 0.47), spoke(0, 91.46, 0.47), 0.235, LIME, FAR)
        arch(
            g,
            lambda u, h, d=0, spoke=spoke: spoke(u, h, 0.49 + d),
            0,
            85.17,
            87.36,
            0.66,
            DARK,
            divisions=1,
        )
        for h, r in ((92.4, 0.34), (97.9, 0.26), (103.1, 0.145)):
            disc(g, spoke, 0, h, r, 0.12, DARK, 12, MID)
            arc(g, spoke, 0, h, r, 0.072, 0.16, CREAM, MID, 12, full=True)
        a += pi / 8
        g.beam(
            (x + 6.18 * cos(a), 6.18 * sin(a), 84.76),
            (x + 0.16 * cos(a), 0.16 * sin(a), 109.24),
            0.176,
            LIME,
            FAR,
        )
    g.post((x, 0), 6.17, 84.16, 84.81, WARM, FAR)
    frustum(g, (x, 0), 6.18, 0.16, 84.79, 109.24, STONE, FAR)
    for y, r in [(90, 4.98), (95.46, 3.61), (100.9, 2.29), (106.41, 0.94)]:
        g.post((x, 0), r, y, y + 0.118, CREAM, MID)
    cross(g, 6, 0, 109.14, 1.25)


def church():
    g = Mesh(
        lambda p: (
            np.asarray(p) @ np.array([[0.93674, -0.35002], [0.35002, 0.93674]])
            + (7124, -1234)
        )
    )
    nave(
        g,
        x0=6.9,
        x1=83.2,
        half=6.67,
        aisle=15.64,
        crossing=55.5,
        arm=19.93,
        transept=6.24,
        base=30.78,
        low=52.9,
        high=61.32,
        ridge=67.45,
        bays=[(7.23, 49.29, 6), (61.71, 83.2, 3)],
        returns=False,
    )
    apsis(g, 83.18, 7.2, 34.2, 59.86, 64.7)
    for z in (-8.9, 0, 8.9):
        x = 91.4 if z == 0 else 85.12
        g.post((x, z), 5.6, 33.21, 54.1, STONE, FAR, 16)
        g.post((x, z), 5.72, 53.85, 54.36, CREAM, FAR, 16)
        frustum(g, (x, z), 5.74, 0.19, 54.36, 56.04, WARM, FAR, 16)
    steps(g)
    facade(g)
    clocher(g)
    return g


def build():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, names[: names.index("reuilly.ikh") + 1])
    q = patch.building(54927)
    ring = sh.Polygon(json.loads(Path(__file__).with_name("plan.json").read_text()))
    m = components(q) == 0
    assert (
        m.sum() == 1063
        and sh.contains_xy(ring.buffer(0.75), *q["p"][m, :, ::2].mean(1).T).mean()
        > 0.95
    )
    patch.rebuild_structure(54927, q[~m])
    foundation(patch)
    patch.add(church())
    patch.save(ROOT / "croix.ikh")


if __name__ == "__main__":
    build()
