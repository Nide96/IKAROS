"""Exercise the shipped sculpture vertices without GIS bindings or a GPU."""

import json
import math
import struct
import unittest

from test_paris_rives import PARIS, faces

TOOLS = PARIS.parents[1] / "tools"
FRAMES = {
    key: survey["frame"]
    for path in ("paris_cite.json", "paris_rives.json")
    for key, survey in json.loads((TOOLS / path).read_text()).items()
    if key in {"michel", "republique", "chapelle"}
}


def sculpted(name, tag, turn=0):
    """Right, height and outward distance in the photographed facade frame."""
    x0, z0, angle = FRAMES[name]
    c, s = math.cos(angle + turn), math.sin(angle + turn)
    for tri, raw in faces(name, 44, tag):
        x, y, z = tri[:3]
        u = c * (x - x0) + s * (z - z0)
        v = c * (z - z0) - s * (x - x0)
        if name == "michel":
            u, v = -u, -v
        elif name == "chapelle":
            u, v = v, -15.24 - u
        yield u, y, v, raw


def count(points, left, right, low, high, back, front):
    return sum(
        left < x < right and low < y < high and back < v < front
        for x, y, v, _ in points
    )


class Sculptures(unittest.TestCase):
    def test_allegories_are_distinct(self):
        # The torch is on the viewer's right, the rolled flag to the
        # left and the two children project beyond the mother's knee.
        for angle, box, label in [
            (-math.pi / 3, (1.51, 2.21, 20.48, 21.62, 3.1, 4.12), "torch"),
            (math.pi / 3, (-1.84, -0.75, 19.65, 20.84, 3.23, 4.67), "flag"),
            (math.pi, (0.12, 0.64, 16.83, 17.36, 5.57, 6.17), "first reader"),
            (math.pi, (0.81, 1.28, 16.65, 17.12, 5.39, 6.13), "second reader"),
        ]:
            with self.subTest(label=label):
                self.assertGreater(count(sculpted("republique", 227, angle), *box), 40)

    def test_bronze_group(self):
        rep = list(sculpted("republique", 222))
        self.assertGreater(count(rep, -2.86, -1.62, 34.02, 35.14, 0.27, 1.34), 35)
        self.assertGreater(count(rep, -2.44, -1.19, 13.07, 13.92, 7.23, 8.35), 300)
        self.assertGreater(count(rep, 1.28, 1.92, 27.28, 28.76, -0.62, 0.65), 75)

    def test_wings_blade_and_chimeras(self):
        points = list(sculpted("michel", 226))
        # The sword runs behind the head. The pointing hand reaches higher.
        self.assertGreater(count(points, -1.24, -0.56, 18.3, 18.65, 0.23, 1.17), 55)
        self.assertGreater(count(points, 0.27, 0.68, 18.8, 19.81, 0.59, 1.2), 20)
        for side in (-1, 1):
            self.assertGreater(
                count(
                    points,
                    side * 1.17 - 0.26,
                    side * 1.17 + 0.26,
                    16.56,
                    17.42,
                    -0.19,
                    1.19,
                ),
                160,
            )
            self.assertGreater(
                count(
                    points,
                    side * 5.13 - 1.09,
                    side * 5.13 + 1.09,
                    10.65,
                    11.67,
                    4.52,
                    6.82,
                ),
                240,
            )
            for column in (3.563, 7.027):
                x = side * column
                self.assertGreater(
                    count(points, x - 0.43, x + 0.43, 23.62, 24.49, 0.4, 1.3), 220
                )

    def test_upper_and_lower_portal(self):
        stone = list(sculpted("chapelle", 227))
        # Child beside the lower trumeau, raised fingers and book above.
        self.assertGreater(count(stone, 0.16, 0.454, 8.81, 9.17, 0.462, 0.812), 160)
        self.assertGreater(count(stone, -0.483, -0.218, 15.46, 15.87, 0.55, 0.934), 35)
        self.assertGreater(count(stone, 0.114, 0.449, 15.32, 15.75, 0.53, 0.867), 20)
        for side in (-1, 1):
            x = side * 0.853
            self.assertGreater(
                count(stone, x - 0.36, x + 0.36, 34.71, 35.69, 5.63, 6.55), 200
            )
        self.assertGreater(
            count(sculpted("chapelle", 222), -0.7, 0.7, 47.41, 48.76, -26.91, -25.13),
            300,
        )

    def test_casting_normals_and_baked_light(self):
        # The compressed vertex record must retain smooth unit normals and
        # contact shading, with the same finish on all corners of a face.
        for name, tag in (
            ("michel", 226),
            ("chapelle", 227),
            ("republique", 222),
            ("republique", 227),
        ):
            shades = set()
            with self.subTest(name=name, tag=tag):
                for _, data in faces(name, 44, tag):
                    if data[19::24] != bytes([tag]) * 3:
                        self.fail("Mixed surface tags")
                    for offset in (0, 24, 48):
                        n = struct.unpack_from("3b", data, offset + 12)
                        if not 125.5 <= math.hypot(*n) <= 128.5:
                            self.fail(f"Invalid surface normal {n}")
                    shades.add(data[16:19])
                self.assertGreater(len(shades), 100)
