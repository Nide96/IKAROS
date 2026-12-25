"""Bake short pieces of street signage from the game's Open Sans Bold.

The generated mesh uses indexed outlines, not a bitmap font or a texture sheet.
The licence and authorship of the original font remain in fonts/OpenSans-OFL.txt.
"""

import math
import sys
from pathlib import Path

import mapbox_earcut as earcut
import numpy as np
from fontTools.pens.basePen import BasePen
from fontTools.ttLib import TTFont
from shapely import Polygon


class Outline(BasePen):
    def __init__(self, glyphs):
        super().__init__(glyphs)
        self.area = Polygon()
        self.path = []

    def _moveTo(self, p):
        self.path = [p]

    def _lineTo(self, p):
        self.path.append(p)

    def _qCurveToOne(self, p1, p2):
        a = np.array(self.path[-1])
        b, c = np.array(p1), np.array(p2)
        count = max(2, math.ceil(math.sqrt(np.linalg.norm(a - 2 * b + c) / 22)))
        for t in np.arange(1, count + 1) / count:
            self.path.append(a * (1 - t) ** 2 + b * (2 * t * (1 - t)) + c * t * t)

    def _closePath(self):
        self.area = self.area.symmetric_difference(Polygon(self.path).simplify(8))


def build(file):
    font = TTFont(Path(__file__).resolve().parents[1] / "fonts/OpenSans-Bold.ttf")
    chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-É' "
    glyphs = font.getGlyphSet()
    outlines, faces, records = [], [], []
    for ch in chars:
        key = font.getBestCmap()[ord(ch)]
        pen = Outline(glyphs)
        glyphs[key].draw(pen)
        base, idx = len(outlines), len(faces)
        for poly in getattr(pen.area, "geoms", [pen.area]):
            if poly.is_empty:
                continue
            rings = [np.array(r.coords)[:-1] for r in [poly.exterior, *poly.interiors]]
            vertices = np.vstack(rings)
            ends = np.cumsum([len(r) for r in rings], dtype="u4")
            offsets = earcut.triangulate_float64(vertices, ends)
            faces.extend(offsets + (len(outlines) - base))
            outlines.extend(np.rint(vertices).astype(int).tolist())
        records.append(
            [base, len(outlines) - base, idx, len(faces) - idx, glyphs[key].width]
        )
    print("// Open Sans Bold, The Open Sans Project Authors, SIL OFL 1.1.", file=file)
    print("// See fonts/OpenSans-OFL.txt and tools/furniture_letters.py.", file=file)
    print("// clang-format off", file=file)
    print(f'inline constexpr std::u32string_view alphabet = U"{chars}";', file=file)
    print(f"inline constexpr float capHeight = {font['OS/2'].sCapHeight}.f;", file=file)
    for typ, name, data, chunk in [
        ("Letter", "letters", records, 4),
        ("Knot", "knots", outlines, 9),
        ("uint16_t", "indices", faces, 32),
    ]:
        print(f"inline constexpr {typ} {name}[]{{", file=file)
        for i in range(0, len(data), chunk):
            part = data[i : i + chunk]
            row = [
                str(x) if typ == "uint16_t" else "{" + ",".join(map(str, x)) + "}"
                for x in part
            ]
            print("    " + ",".join(row) + ",", file=file)
        print("};", file=file)
    print("// clang-format on", file=file)


if __name__ == "__main__":
    with Path(sys.argv[1]).open("w") as out:
        build(out)
