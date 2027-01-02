"""Station approaches, after Ligne 2. Metric offsets in each local yard frame.
Paris-Lyon reference: OpenStreetMap ways 115915736, 46931361, 115880286,
115879152. Fit the track centres between the existing canopy footprints.
"""

from math import cos, sin
import re
import numpy as np
from paris_architecture import ROOT
from paris_halles import Overlay
from paris_halles_mesh import Mesh, MID, FAR
from paris_douze.halle import (
    TRANSFORM,
    BALLAST,
    STEEL,
    RED,
    BLUE,
    WHITE,
    SURFACE,
    GREEN,
    CREAM,
    BROWN,
    GLOW,
)
from paris_cite_letters import inscription
from paris_onze_eglises.build import components

STEEL_HEAD = (32, (170, 172, 168))
SLEEPER = (0, (123, 116, 105))
TIE = (0, (101, 94, 85))
STRIP = (0, (225, 209, 157))
# base, island separation and approach lengths measured from old bed ends
YARDS = [
    (
        4823.8,
        -2643.3,
        0.305,
        25.85,
        -55.65,
        13.75,
        79.18,
        218.91,
        [(4, 1, 190), (6, -1, 250), (7, 1, 171), (8, -1, 198), (8, 1, 226)],
    ),
    (
        5181.3,
        -2361.8,
        0.37,
        18.67,
        -83.3,
        14.01,
        136.0,
        224.1,
        [
            (4, -1, 107),
            (4, 1, 182),
            (5, 1, 198),
            (6, -1, 178),
            (6, 1, 136),
            (7, -1, 118),
            (8, -1, 122),
        ],
    ),
    (2614.0, -2163.8, -0.165, 11.43, -78.37, 14.86, -11.64, 130.0, [(6, 1, 131)]),
]


def track(g, u, start, end, h, buffer=False, front=True):
    # Rise out of the platform throat on a 20 m vertical curve. On the
    # older yards the bare terrain crosses the former rail datum.
    def level(v):
        f = max(0.0, min(1.0, v / 20.0))
        return h if buffer else h + 0.21 * f * f * (3 - 2 * f)

    stations = [start, end] if buffer else [*range(21), end]
    for v, w in zip(stations, stations[1:]):
        z, y = level(v), level(w)

        def beam(x, low, top, width, mat, reach=FAR):
            m = (low + top) * 0.5
            g.beam(
                (x, v, z + m), (x, w, y + m), width, mat, reach, top - low, ends=False
            )

        beam(u, -1.35, -0.27, 3.36, BALLAST)
        # Sloped ballast shoulders soften the join with the aerial imagery.
        for side in (-1, 1):
            inner, outer = u + side * 1.67, u + side * 2.08
            g.quad(
                (inner, v, z - 0.27),
                (outer, v, z - 0.58),
                (outer, w, y - 0.58),
                (inner, w, y - 0.27),
                (0, (105, 95, 85)),
            )
        for sign in (-1, 1):
            a = u + sign * 0.7175
            beam(a, -0.28, -0.142, 0.144, BROWN, MID)
            beam(a, -0.155, -0.037, 0.07, BROWN)
            beam(a, -0.038, 0, 0.096, STEEL_HEAD)
    for k in range(int((end - start) / 0.65)):
        v = start + 0.12 + 0.65 * k
        top = level(v)
        g.box(
            u - 1.23,
            v,
            u + 1.23,
            v + 0.224,
            top - 0.271,
            top - 0.165,
            SLEEPER if (k * 17) % 11 > 3 else TIE,
            120,
        )
    h = level(end)
    # Buffers face the approach, with paired white reflector plates.
    v = start + 2 if buffer and front else end - 1
    for side in (-0.72, 0.72):
        g.beam(
            (u + side, v + (-1.6 if buffer and front else 1.0), h),
            (u + side, v, h + 0.91),
            0.148,
            STEEL,
            MID,
        )
        g.box(
            u + side - 0.115, v - 0.09, u + side + 0.115, v + 0.09, h, h + 0.91, STEEL
        )
    g.box(u - 1.23, v - 0.14, u + 1.23, v + 0.14, h + 0.79, h + 1.13, RED)
    for side in (-0.86, 0.86):
        g.box(
            u + side - 0.14,
            v - 0.15,
            u + side + 0.14,
            v + 0.15,
            h + 0.85,
            h + 1.07,
            WHITE,
            MID,
        )


def models():
    for x0, z0, angle, h, first, spacing, start, length, extra in YARDS:
        east = np.array([cos(angle), sin(angle)])
        south = np.array([-sin(angle), cos(angle)])
        tilted = x0 == 2614.0
        axis = -0.396 * east - 0.91825 * south if tilted else -south
        axis = axis / np.linalg.norm(axis)
        turn = np.array([[axis[1], -axis[0]], axis])
        for i, k, dist in extra:
            island = first + i * spacing
            origin = (
                (x0, z0)
                + (island + k * (4.63 if tilted else 0.315 * spacing)) * east
                + start * south
            )
            front = origin + axis * (length + (0.389 * island if tilted else 0))
            g = Mesh(lambda pts: np.asarray(pts) @ turn + front)
            track(g, 0, 0, dist, h)
            # Twin stop lamps and setback marker on the short sidings.
            for x in (-0.77, 0.77):
                g.box(
                    x - 0.08,
                    dist - 1.18,
                    x + 0.08,
                    dist - 0.83,
                    h + 1.32,
                    h + 1.47,
                    RED,
                    MID,
                )
            for x in (-1.35, 1.35):
                g.box(
                    x - 0.06,
                    dist - 5.3,
                    x + 0.06,
                    dist - 5.16,
                    h - 0.18,
                    h + 0.26,
                    WHITE,
                    MID,
                )
            # Cantilevered catenary supports on the platform side. Keep the
            # narrow gap between adjacent running lines free of stanchions.
            if not tilted and dist > 100:
                x = k * 2.15
                for v in range(32, dist - 8, 43):
                    g.box(
                        x - 0.21,
                        v - 0.23,
                        x + 0.21,
                        v + 0.23,
                        h - 1.18,
                        h + 0.36,
                        SURFACE,
                    )
                    g.box(
                        x - 0.082,
                        v - 0.075,
                        x + 0.082,
                        v + 0.075,
                        h + 0.35,
                        h + 6.84,
                        GREEN,
                    )
                    g.beam((x, v, h + 5.33), (0.27 * x, v, h + 6.63), 0.092, STEEL, MID)
                    g.beam(
                        (x, v, h + 6.65), (-0.21 * x, v, h + 6.65), 0.115, GREEN, FAR
                    )
                    if v + 43 < dist - 8:
                        g.beam(
                            (0, v, h + 5.67), (0, v + 43, h + 5.67), 0.046, BROWN, 140
                        )
                    g.beam((0, v, h + 6.64), (0, v, h + 5.67), 0.056, GREEN, MID)
            yield g
    g = Mesh(TRANSFORM)
    # Accessible boarding aprons. Keep the centre strip clear for
    # luggage and benches and ramp back to the original hall floor.
    for edge, d in ((26.42, 1), (44.78, -1), (60.90, -1), (84.2, 1)):
        lo, hi = sorted((edge, edge + d * 1.72))
        g.box(lo, 39, hi, 176, 12.31, 12.802, SURFACE)
        a, b = sorted((edge + 0.16 * d, edge + 0.36 * d))
        g.box(a, 39, b, 176, 12.80, 12.819, STRIP, MID)
        for start, end in ((39, 30), (176, 185)):
            g.quad(
                (lo, start, 12.802),
                (hi, start, 12.802),
                (hi, end, 12.323),
                (lo, end, 12.323),
                SURFACE,
            )
            for x in (lo, hi):
                g.tri((x, start, 12.31), (x, start, 12.802), (x, end, 12.323), SURFACE)
    # The original Hall 1 is partially buried in uneven terrain. Keep
    # a continuous steel crown above it, including at the wheel contacts.
    for u, stop in (
        (24.64, 378.55),
        (37.73, 371.97),
        (46.56, 371.97),
        (53.62, 371.97),
        (62.68, 371.95),
        (69.24, 371.95),
        (82.42, 394.35),
    ):
        for side in (-0.7175, 0.7175):
            r = u + side
            g.box(r - 0.054, 34, r + 0.054, stop, 12.068, 12.212, STEEL_HEAD)
    # Continue the four central platform roads beyond the roof of Hall 1.
    for u, first, last in (
        (37.73, 371.97, 507),
        (46.56, 371.97, 533),
        (53.62, 371.97, 524),
        (62.68, 371.95, 546),
        (69.24, 371.95, 542),
    ):
        track(g, u, first, last, 12.212, True, False)
    for u, end in [
        (91.91, 566),
        (95.52, 555),
        (105.0, 548),
        (108.44, 529),
        (118.1, 557),
        (121.6, 540),
    ]:
        track(g, u, 218, end, 12.35, True)
    for j, (a, b) in enumerate([(97.30, 103.22), (110.22, 116.32), (123.38, 129.36)]):
        x = (a + b) * 0.5
        g.box(a, 215, b, 447, 10.4, 12.94, SURFACE)
        for t in (a + 0.28, b - 0.50):
            g.box(t, 215, t + 0.22, 447, 12.938, 12.957, STRIP, MID)
        # Butterfly roofs. Leave the sides and both ends open.
        for d in (-1, 1):
            lip = x + d * 3.14
            for y, material in ((17.40, STEEL), (17.52, (10, (116, 127, 136), 128))):
                g.quad(
                    (x, 215, y),
                    (x, 447, y),
                    (lip, 447, y + 0.41),
                    (lip, 215, y + 0.41),
                    material,
                )
            g.beam((lip, 215, 17.87), (lip, 447, 17.87), 0.18, CREAM, FAR)
            for w in range(220, 445, 14):
                g.beam(
                    (x + d * 1.52, w, 17.45),
                    (x + d * 1.52, w + 6, 17.45),
                    0.09,
                    GLOW,
                    120,
                )
        for v in range(225, 448, 14):
            g.box(x - 0.133, v - 0.14, x + 0.133, v + 0.14, 12.94, 17.47, GREEN)
            for s in (-1, 1):
                g.beam((x, v, 15.88), (x + s * 2.91, v, 17.77), 0.122, STEEL, MID)
            if (v - 225) % 56 == 14:
                g.box(x - 1.14, v - 0.14, x + 1.14, v + 0.14, 14.85, 15.55, BLUE, MID)
                for d in (-1, 1):
                    inscription(
                        g,
                        lambda u, z, y: (x + u * d, v + 0.16 * d, y),
                        "LYON",
                        14.99,
                        0,
                        0.068,
                        WHITE,
                        95,
                    )
        for v in range(230, 440, 28):
            g.box(x - 0.25, v, x + 0.25, v + 3.1, 13.3, 13.39, BROWN, 100)
            for w in (v + 0.26, v + 2.84):
                g.box(x - 0.16, w, x + 0.16, w + 0.09, 12.94, 13.31, STEEL, 100)
    for left, right, axes, start, stop in (
        (35, 72, (37.73, 46.56, 53.62, 62.68, 69.24), 398, 494),
        (89, 125, (91.91, 95.52, 105.0, 108.44, 118.1, 121.6), 452, 516),
    ):
        for v in range(start, stop + 1, 32):
            for x in (left, right):
                g.box(x - 0.28, v - 0.28, x + 0.28, v + 0.28, 10.0, 12.51, SURFACE)
                g.box(x - 0.105, v - 0.12, x + 0.105, v + 0.12, 12.5, 20.45, GREEN)
            for y in (19.57, 20.36):
                g.beam((left, v, y), (right, v, y), 0.116, STEEL, FAR)
            for x in range(left, right):
                a, b = (19.57, 20.36) if x % 2 else (20.36, 19.57)
                g.beam((x, v, a), (x + 1, v, b), 0.063, STEEL, MID)
            for x in axes:
                g.beam((x, v, 19.58), (x, v, 18.12), 0.071, GREEN, MID)
                if v < stop:
                    g.beam((x, v, 18.12), (x, v + 32, 18.12), 0.044, BROWN, 138)
    yield g


if __name__ == "__main__":
    text = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        text[
            text.index("districtFiles") : text.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, names[: names.index("aiguilles.ikh")])
    # Generic apartment geometry was fitted to the shelters and their
    # eastern tips. Remove complete connected pieces only. The large wing
    # (component 3) and neighbouring city buildings remain untouched.
    for block, parts, total in (
        (50717, [0, 1, 2, 4, 5, 6, 7, 8, 9, 10], 249),
        (50718, [0], 14),
    ):
        original = patch.building(block)
        mask = np.isin(components(original), parts)
        if mask.sum() != total or not (~mask).any():
            raise ValueError(f"Unexpected canopy layout at {block}")
        patch.rebuild_structure(block, original[~mask])
    for g in models():
        patch.add(g, limit=3400)
    patch.save(ROOT / "aiguilles.ikh")
