"""Rebuild only the generic Chalon-Luxembourg and Ourscamp envelopes."""

import argparse
import hashlib
import json
import re
import zlib
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT, VERTEX
from paris_asnier_survey import CHALON, DATA, DIGEST, HOUSE, LOGIS, OURS, STREET, TILE
from paris_guichets_sol import recut
from paris_halles import Overlay, encode, nearby
from paris_halles_mesh import Mesh
from paris_sens import append

# Whole unpacked source block (before and after Miron), followed by
# half-open ranges in its active version. 117 triangles on w55620201,
# 249 on the two wings w55626691 and w55626681 of w1124000012.
CUTS = {
    7409: (
        "8a9ef1e6801904b46eb93859057d40188b3a9bafc33b9573321959b24be8db57",
        "db6b3e89177e43a0292e16ab48c7d1a161ecd45a76b9eae8cb7dd64c412b7f2f",
        ((72, 84), (120, 125)),
    ),
    7410: (
        "afa1fd1e13d98cc2bbcfc81ba118fb82340b1e7f39b5cd1184be03c217ac8175",
        "afa1fd1e13d98cc2bbcfc81ba118fb82340b1e7f39b5cd1184be03c217ac8175",
        ((84, 96), (108, 115)),
    ),
    17362: (
        "45910d2581683e36e57a99e60346f1a2f4b3cf26d5a1a5b820c3f5eec4133323",
        "1ec01b08a8eb7c88f16c8504ababb7e4ab3d693dcfeac28601ee51e8739e5762",
        ((119, 127), (219, 224), (1392, 1473), (1844, 1851)),
    ),
    17363: (
        "67460896da48da470588515eac56b9f0ae35f41b758d326957086c244cfc8047",
        "67460896da48da470588515eac56b9f0ae35f41b758d326957086c244cfc8047",
        ((134, 150), (206, 209), (1943, 2052), (2317, 2322)),
    ),
    21218: (
        "427c9a8dea8162b515c42b074841ec5be231d802384ff1c73931524674c4496c",
        "c3c361c2f396fe73269086d4c76bcd94de20a7ef3c2a699a5bc98f5a5dbaa081",
        ((24, 26), (32, 35), (86, 88), (94, 97), (148, 150), (156, 159)),
    ),
    21219: (
        "e5202d38c28345f05d802297e7c8b70dc08c4ca7f2a9d80d1b4541eef634982c",
        "e5202d38c28345f05d802297e7c8b70dc08c4ca7f2a9d80d1b4541eef634982c",
        ((6, 12), (14, 15), (21, 27), (29, 30), (36, 42), (44, 45)),
    ),
    24804: (
        "8098c312f117b2cbd76c4e5a56a0fa545a3de47f358c92aebd638b7d0edbbb5f",
        "ca0d65fd0ef5def2b7fc537f854b6df8220a2f759dd3b4e6680d3036d774e252",
        ((24, 26), (32, 35)),
    ),
    24805: (
        "7f19198d206084eb42409027c93bcb7d9dd73057c33147856367b15a1448581c",
        "7f19198d206084eb42409027c93bcb7d9dd73057c33147856367b15a1448581c",
        ((6, 12), (14, 15)),
    ),
    28389: (
        "ba7ca2c43bd4daa16b34188f2e71d100b54ab6c623de396cdf317f2b623b58e7",
        "eb2c6fcf619dc161c302671115afdeec43813eaf9223637c2d5e25ac7067e048",
        ((24, 26), (30, 33), (84, 86), (90, 93), (144, 146), (150, 153)),
    ),
    28390: (
        "b243125413b88747b2594a3c0b1fd6547da2b4e4c0a551212401d8570accc5e5",
        "b243125413b88747b2594a3c0b1fd6547da2b4e4c0a551212401d8570accc5e5",
        ((6, 12), (14, 15), (21, 27), (29, 30), (36, 42), (44, 45)),
    ),
    31974: (
        "76beda93d093ad9b7665dc94f33ed27e03015d3e91b4a3a9e799a781278d48f3",
        "fc8ab57121456d48f76788d81234cf42be25a451ffb81024762afe6f7b467122",
        ((24, 26), (30, 33)),
    ),
    31975: (
        "48b9c3e7b7530d1576be698dae03643b3f012230328a8259540dfb27fbe9c119",
        "48b9c3e7b7530d1576be698dae03643b3f012230328a8259540dfb27fbe9c119",
        ((6, 12), (14, 15)),
    ),
}


def previous():
    header = (ROOT.parents[1] / "src/metro.hpp").read_text()
    files = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    return files[: files.index("asnier.ikh")]


def strip(root, patch):
    from paris_miron import CUTS as miron

    # Match the raw and surviving byte streams. Tiles cut by Miron must
    # consist of the original triangles minus exactly its own selection.
    houses = [
        sh.transform(sh.Polygon(p), f.world).buffer(0.89)
        for p, f in [(HOUSE, OURS), (STREET, CHALON), (LOGIS, CHALON)]
    ]
    count = np.zeros(2, dtype=int)
    seen = set()
    for i, layer, detail, size, _, raw in nearby(
        root, (4885, 172, 4955, 301), include_relief=False
    ):
        if i not in CUTS:
            continue
        old, active, spans = CUTS[i]
        if detail != 0 or hashlib.sha256(raw).hexdigest() != old:
            raise ValueError(f"Unverified original mesh {i}")
        mesh = raw
        if i in miron:
            path, offset, n, size, _, *lod = (
                patch.structures if layer == 1 else patch.accessories
            )[i]
            if path.name != "miron.ikh" or any(lod):
                raise ValueError(f"Unexpected shared block {i}")
            with path.open("rb") as f:
                f.seek(offset)
                mesh = np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(
                    n, 3
                )
            keep = np.ones(len(raw), bool)
            for a, b in miron[i][2]:
                keep[a:b] = False
            if mesh.tobytes() != raw[keep].tobytes():
                raise ValueError(f"Non-generic shared geometry in {i}")
        if hashlib.sha256(mesh).hexdigest() != active:
            raise ValueError(f"Changed active block {i}")
        mask = np.zeros(len(mesh), bool)
        for a, b in spans:
            mask[a:b] = True
        p = mesh[mask]["p"][:, :, ::2]
        points = p.reshape(-1, 2).T
        if not sh.intersects_xy(sh.union_all(houses), *points).all():
            raise ValueError(f"Selection beyond party walls in {i}")
        n = sh.intersects_xy(houses[0], *p.mean(axis=1).T).sum()
        count += [n, len(p) - n]
        if i in patch.structures:
            patch.rebuild_structure(i, mesh[~mask])
        elif i in patch.accessories:
            patch.records[i] = (len(mesh), size, *encode(258, detail, mesh[~mask]))
        else:
            patch.replace(i, len(mesh), size, layer, detail, mesh[~mask])
        seen.add(i)
    if seen != CUTS.keys() or count.tolist() != [117, 249]:
        raise ValueError(f"Incomplete removal {seen} {count}")
    print(
        f"Ourscamp {count[0]}, Chalon {count[1]} original faces on {len(seen)} blocks"
    )


class Ground:
    def __init__(self, h, k):
        self.court = sh.Polygon(
            [
                (-7.35, -25.65),
                (6.3, -25.84),
                (6.33, -11.28),
                (1.6, -11.18),
                (1.6, -0.84),
                (-2.51, -0.84),
                (-2.51, -11.12),
                (-7.31, -11.1),
            ]
        )
        self.garden = sh.box(-7.05, -65.91, 6.03, -42.14)
        self.shop = sh.transform(
            sh.box(-4.93, 0.11, 4.62, 13.91), lambda p: CHALON.from_frame(OURS, p)
        )
        self.extent = sh.union_all([self.court, self.shop, self.garden])
        self.lawn = sh.box(-4.81, -62.91, 3.32, -49.91)
        self.gutter = sh.box(-0.804, -21.91, -0.575, -2)
        self.apron = sh.box(-6.48, -24.83, 5.15, -12.24)
        self.edges = sh.union_all(
            [
                self.extent.boundary,
                self.extent.buffer(-1).boundary,
                self.lawn.boundary,
                self.gutter.boundary,
                self.apron.boundary,
            ]
        )
        self.h = h
        self.k = k

    def profile(self, coords, initial):
        v = coords[:, 1]
        h = self.h
        level = np.interp(
            v,
            [-60, -50, -24, -18, -13, -0.7],
            [
                h["garden"],
                h["lawn"],
                h["perron"] - 0.47,
                h["centre"],
                h["court"],
                h["threshold"] + 0.065,
            ],
        )
        level = np.where(sh.contains_xy(self.shop, *coords.T), self.k["shop"], level)
        d = sh.distance(sh.points(coords), self.extent.boundary)
        return np.where(
            sh.contains_xy(self.extent, *coords.T),
            initial + (level - initial) * np.minimum(1, d),
            initial,
        )

    def label(self, coords, mesh):
        if np.any(mesh["tag"] != 0) or not np.all(mesh["rgb"] == [175, 170, 155]):
            raise ValueError("Non-generic ground under one of the houses")
        points = coords.mean(axis=1).T
        for shape, ident, tag, rgb in (
            (self.court, 36, 6, (176, 166, 144)),
            (self.apron, 36, 6, (155, 146, 129)),
            (self.gutter, 36, 6, (118, 111, 102)),
            (self.shop, 36, 6, (149, 119, 87)),
            (self.garden, 5, 0, (197, 185, 158)),
            (self.lawn, 31, 22, (107, 135, 72)),
        ):
            mask = sh.contains_xy(shape, *points)
            mesh["id"][mask], mesh["tag"][mask], mesh["rgb"][mask] = ident, tag, rgb
            mesh["uv"][mask] = coords[mask]


def build(root, output):
    from paris_asnier_chalon import chalon
    from paris_asnier_ourscamp import ourscamp

    data = json.loads(DATA.read_text())
    if data["tile"] != TILE or data["sha256"] != DIGEST:
        raise ValueError("Unexpected IGN source")
    patch = Overlay(root, after=previous())
    strip(root, patch)
    h, k = (
        {name: v[1] for name, v in data[label].items()}
        for label in ["chalon", "ourscamp"]
    )
    recut(root, patch, Ground(h, k), CHALON.local, CHALON.world, "Chalon and Ourscamp")
    if patch.records.keys() - CUTS.keys() != {2166, 2230}:
        raise ValueError("Unexpected floor tile")
    a, b = Mesh(CHALON.world), Mesh(OURS.world)
    chalon(a, h)
    ourscamp(b, k)
    append(patch, [a, b])
    patch.save(output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--output", type=Path, default=ROOT / "asnier.ikh")
    build(ROOT, cli.parse_args().output)
