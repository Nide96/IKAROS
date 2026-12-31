"""One IKH1 overlay after voltaire.ikh. The patch also clears the west nave of Saint-Antoine."""

import argparse
import re
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_architecture import ROOT, VERTEX
from paris_douze_aligre.hall import hall
from paris_douze_aligre.viaduc import SECTIONS, STAIRS, WALK, local, place, viaduc
from paris_douze_axes.arbres import corriger
from paris_est68.trees import GroundQuery
from paris_faubourg import emit
from paris_halles import Overlay, encode, nearby
from paris_onze_eglises.build import check, components

BOUND = (5980, 820, 6785, 1480)
# Index, connected-component label and exact expected number of triangles.
CUTS = {
    # The west nave straddles both tiles 16079 and 16121.
    16079: {5: 38, 15: 40, 22: 272},
    # Shared building tile spanning the church and the viaduct end wall.
    16121: {1: 275, 5: 2},
    50665: {4: 13},
    50689: {0: 14, 8: 14},
    50690: {11: 21},
    50712: {6: 106, 15: 38},
    50714: {0: 21},
    50739: {0: 51},
}
GROVES = {
    51106: 4,
    51107: 14,
    51127: 13,
    51128: 6,
    51146: 8,
    51147: 2,
    51167: 16,
    51184: 3,
    51185: 6,
}


def prior():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    return Overlay(ROOT, names[: names.index("voltaire.ikh") + 1])


def trim(i, q):
    labels = components(q)
    for j, n in CUTS[i].items():
        assert int((labels == j).sum()) == n, (i, j, n)
    return q[~np.isin(labels, list(CUTS[i]))]


def plants(patch, gardens):
    # The terrain projection had put the old planting under shop level. Retain
    # the same crown types and colours, lifting trunks onto the elevated beds.
    def replant(q, n):
        result = q.copy()
        x, z = local(q[:, [0, 2]]).T
        sel = (x > -312) & (x < 570) & (abs(z) < 5)
        assert int(sel.sum()) == n
        for i in np.flatnonzero(sel):
            u = x[i]
            # Keep a clear centre line. A few old points follow the median instead of
            # the actual soil beds, or lie on the metal cross-street spans.
            u = min(
                (np.clip(u, a + 0.82, b - 0.82) for a, b, n in SECTIONS),
                key=lambda xx: abs(xx - u),
            )
            # Crown radii for the three shipped tree prototypes are 4.16,
            # 4.16 and 3.33 metres. Give the walk a clear centre even with
            # the actual rotational offsets and low limbs used by physics.
            v = np.copysign(min(4.24, 3.86 + abs(z[i]) * 0.092), z[i])
            result[i, 3] = min(result[i, 3], 0.933 if q[i, 8] == 7 else 0.723)
            # Lower crowns at the bridge entrances so fast moving twigs
            # stay out of the near foreground as the path opens.
            if any(min(abs(u - a), abs(u - b)) < 3.36 for a, b, _ in SECTIONS):
                result[i, 3] *= 0.88
            if v < 0 and any(st - 9.5 < u < st + 2.06 for st in STAIRS):
                v = -v
            result[i, [0, 2]] = place((u, v))
            result[i, 1] = WALK - 0.134
            gardens.append((u, v))
        return result

    for i, k, d, size, b, q in nearby(ROOT, BOUND, include_relief=False):
        if i in (39572, 39573):
            patch.replace(i, len(q), size, 3, 0, replant(q, 1))
    with (ROOT / "faubourg.ikh").open("rb") as f:
        _, _, n = struct.unpack("<4sII", f.read(12))
        for i, _, _, k, d, c, b, *bbox in struct.iter_unpack("<7I6f", f.read(n * 52)):
            if i not in GROVES:
                f.seek(b, 1)
                continue
            assert k == 3 and patch.groves[i] == ("faubourg.ikh", c, b)
            q = np.frombuffer(zlib.decompress(f.read(b)), "<f4").reshape(-1, 9)
            patch.records[i] = (c, b, *encode(3, 0, replant(q, GROVES[i])))
    assert len(gardens) == sum(GROVES.values()) + 2
    rng = np.random.default_rng(81579)
    add = []
    for a, b, n in SECTIONS:
        for i in range(n):
            for sign in (-1, 1):
                u = a + (i + 0.44) * (b - a) / n
                v = sign * rng.uniform(3.43, 4.23)
                if v < 0 and any(st - 9.5 < u < st + 2.06 for st in STAIRS):
                    continue
                if min(np.hypot(u - x, v - z) for x, z in gardens) < 5.9:
                    continue
                x, z = place((u, v))
                gardens.append((u, v))
                add.append(
                    [
                        x,
                        WALK - 0.14,
                        z,
                        rng.uniform(0.51, 0.705),
                        rng.uniform(0, 6.28),
                        *rng.uniform(0.86, 1.08, 3),
                        int(rng.integers(5, 8)),
                    ]
                )
    for segment in np.array_split(np.array(add, "<f4"), 5):
        emit(patch, 3, segment)
    print("Trees anchored", len(gardens) - len(add), "infill trees", len(add))


def build():
    patch = prior()
    ground = []
    for i, k, d, size, b, q in nearby(ROOT, BOUND, include_relief=False):
        if i in patch.claimed:
            continue
        if k == 0:
            ground.append(q)
        if i in CUTS:
            patch.replace(i, len(q), size, k, d, trim(i, q))
        if i == 7955:
            x, z = local(q["p"].mean(1)[:, ::2]).T
            mask = (abs(z) < 6.2) & (x > -283) & (x < -280)
            assert mask.sum() == 12
            patch.replace(i, len(q), size, k, d, q[~mask])
    for i in CUTS:
        if i in patch.structures:
            patch.rebuild_structure(i, trim(i, patch.building(i)))
    for i, (src, off, n, size, b) in patch.ground.items():
        if b[3] < BOUND[0] or b[0] > BOUND[2] or b[5] < BOUND[1] or b[2] > BOUND[3]:
            continue
        with src.open("rb") as f:
            f.seek(off)
            ground.append(
                np.frombuffer(zlib.decompress(f.read(size)), VERTEX).reshape(n, 3)
            )
    assert set(patch.records) == set(CUTS) | {7955}
    print(
        "Removed",
        12 + sum(sum(ls.values()) for ls in CUTS.values()),
        "obsolete triangles",
    )
    plants(patch, [])
    corriger(patch)
    survey = GroundQuery(ground)
    for fn in (hall, viaduc):
        print(fn.__name__)
        g = fn(survey)
        if fn == hall:
            patch.add(g)
        else:
            # Keep every draw and collision page in a short section of the linear garden.
            from paris_halles_mesh import Mesh

            strips = {}
            for reach, faces in g.batches.items():
                for face in faces:
                    u = sum(v[0] for v in face[0]) / 3
                    group = int((u + 316) // 112)
                    if group not in strips:
                        strips[group] = Mesh(place)
                    bucket = reach if reach in (0, 1, 58, 132) else 88
                    strips[group].batches[bucket].append(face)
            for key in sorted(strips):
                patch.add(strips[key])
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--output", type=Path, default=ROOT / "aligre.ikh")
    args = parser.parse_args()
    patch = build()
    if args.check:
        check(patch, args.output)
    else:
        patch.save(args.output)
