"""Reopen the six surveyed street doors, two bends and four skylights. IKH after galeries."""

import argparse
import hashlib
from pathlib import Path
import re
import zlib

import numpy as np
from paris_boulevards_survey import axes, FRONTS
from paris_boulevards_sol import Flooring
from paris_boulevards_haut import rise
from paris_galeries import trim
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT, VERTEX, nearby, encode
from paris_halles_mesh import Mesh

# Five entire blocks include party walls inside the passages. Bind the cuts
# to these payloads, not just street map coordinates.
INPUTS = {
    14037: "3eab3905a374ee57dce65a5b42462b9aa3c3b26ddbc14b598f5a885925243bb2",
    14038: "9f419247777b8d4d766bbe3a1de3bbe7be22340b6d2e533cffc36639b5127cdb",
    14039: "0acb27ed759379b552f897c2f9d1ace900c9134c53a1966243ea3b5e120eefa8",
    14067: "cdc3ef7f345e8e44fe5cba0ff708265881529486705005098e823ce53e2c47e7",
    14068: "235bffa01dd102d47acb57f67afd34366d36a1a6f1f0e2d51e0f1afe35923be0",
    52994: "f6d4ae6cd325d50ed58c176b688b4ee5687df96a237770ebcb8b686b73ca2985",
    53124: "710e455b39319d6eb7b5ab7800cfae5f1953c791e86dad937ebf12a9aa13d0cc",
}


def cut(mesh, f, a, b, w, top, lining=None, offset=0.0, slope=0.0):
    # All fields are affine on this segment. Clip already split faces on
    # every subsequent cut so two entrances can share the same block.
    u, v = np.moveaxis(f.frame.local(mesh["p"][:, :, ::2]), -1, 0)
    v -= offset + slope * u
    fields = [u - a, b - u, w + v, w - v]
    if top is not None:
        fields.append(top - mesh["p"][:, :, 1])
    keys = np.flatnonzero(np.all(np.max(fields, axis=2) >= 0, axis=0))
    if not len(keys):
        return mesh
    parts = [
        part for k in keys for part in trim(mesh[k], [d[k] for d in fields], lining)
    ]
    return np.concatenate(
        [np.delete(mesh, keys, axis=0), np.array(parts, dtype=VERTEX)]
    )


class Flashing(Mesh):
    def quad(self, a, b, c, d, *args):
        curb = c[2]
        if max(a[2], b[2]) > curb + 0.001:
            super().quad(
                (*a[:2], max(a[2], curb)), (*b[:2], max(b[2], curb)), c, d, *args
            )


def openings(mesh, f, lining):
    # The roof slot goes through the walls too. Only the lower shop recess
    # reaches beyond the envelope of the new ironwork.
    if f.glass:
        mesh = cut(mesh, f, *f.glass, f.width, None, (lining, f.ridge - rise(f)))
    start, end = f.start - 0.24, f.end + 0.24
    if f.index == 1:
        end = f.length + 2.06
    if f.index == 2:
        start, end = -2.03, f.length + 1.79
    if f.index == 3:
        start = -1.87
    if f.index == 4:
        end = f.length + 1.69
    if f.index == 5:
        start = -1.89
    intervals = [(start, end, 0.0, 0.0)]
    if f.index == 0:
        intervals = [
            (start, f.us[1], f.vs[0], -f.vs[0] / f.us[1]),
            (f.us[1], end, 0.0, 0.0),
        ]
    for a, b, off, slope in intervals:
        mesh = cut(
            mesh,
            f,
            a,
            b,
            f.width + 0.015,
            max(f.low, f.high) + f.soffit + 0.04,
            offset=off,
            slope=slope,
        )
        if f.shop:
            mesh = cut(
                mesh,
                f,
                max(a, f.shop[0] - 0.05),
                min(b, f.shop[1] + 0.05),
                f.width + 0.54,
                max(f.low, f.high) + 3.36,
                offset=off,
                slope=slope,
            )
    return mesh


def streets(patch, arcs):
    base = {
        i: (size, m)
        for i, l, _, size, _, m in nearby(
            ROOT, (3780, -1870, 3890, -1460), include_relief=False
        )
        if i in INPUTS or i in (9408, 11572)
    }
    for f in arcs:
        f.fronts = {}
    for (j, side), (block, k) in FRONTS.items():
        f = arcs[j]
        (x, v), (xx, vv) = f.frame.local(base[block][1]["p"][k, :2, ::2])
        slope = (xx - x) / (vv - v)
        bias = f.vs[side * -1]
        lean = -bias / f.us[1] if j == 0 and not side else 0.0
        origin = (x + (bias - v) * slope) / (1.0 - lean * slope)
        f.fronts[side] = (origin, slope / (1.0 - lean * slope))
        if side:
            f.end = origin
        else:
            f.start = origin
        print(f.name, side, origin)
    lining = Flashing(lambda p: p)
    for i, digest in INPUTS.items():
        if i in patch.accessories:
            src, at, n, size, _, detail = patch.accessories[i]
            with src.open("rb") as file:
                file.seek(at)
                m = np.frombuffer(zlib.decompress(file.read(size)), VERTEX).reshape(
                    n, 3
                )
        else:
            size, m = base[i]
        if hashlib.sha256(m).hexdigest() != digest:
            raise ValueError(f"Check predecessor {i}")
        if i in (52994, 53124):
            # Rue Saint-Marc enamel plaque and lettering from Montorgueil.
            result = m.copy()
            sl = slice(128, 144) if i == 52994 else slice(296, 418)
            p = result["p"][sl, :, ::2]
            uv = arcs[0].frame.local(p)
            uv -= [0.048, 1.56]
            p[:] = arcs[0].frame.world(uv)
            patch.records[i] = (n, size, *encode(258, detail, result))
            continue
        result = m
        for f in arcs:
            result = openings(result, f, lining)
        print(i, len(m), "to", len(result))
        if not np.array_equal(m, result):
            patch.replace(i, len(m), size, 1, 0, result)
    for i in (9408, 11572):
        # Keep the striped Grange-Batelière awning clear of the new jamb.
        size, m = base[i]
        result = m.copy()
        p = result["p"][2:4, :, ::2]
        uv = arcs[4].local(p)
        if not np.all((uv[:, :, 1] < -1.5) & (uv[:, :, 1] > -5.0)):
            raise ValueError("Check awning")
        delta = np.minimum(0.0, -2.27 - uv[:, :, 1])
        uv[:, :, 0] -= 0.06 * delta
        uv[:, :, 1] += delta
        p[:] = arcs[4].world(uv)
        patch.replace(i, len(m), size, 2, 0, result)
    # A former low annex at Jouffroy sits behind the shopfront. Only
    # retain flashing above the new eaves, never in front of glazing.
    patch.add(lining, limit=2100)


def current():
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    return Overlay(ROOT, order[: order.index("galeries.ikh") + 1])


def build(patch):
    arcs = axes()
    streets(patch, arcs)
    recut(
        ROOT,
        patch,
        Flooring(arcs),
        np.asarray,
        np.asarray,
        "Boulevards",
        materials=(5, 36),
    )
    return arcs


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    opt = cli.parse_args()
    patch = current()
    arcs = build(patch)
    from paris_boulevards_detail import galleries

    for g in galleries(arcs):
        patch.add(g, limit=2450)
    patch.save(opt.out)
