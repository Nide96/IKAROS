"""Reopen four thresholds and two skylights. Keep the two original IKH roofs on the porches."""

import argparse
import hashlib
import json
import re
import zlib
from pathlib import Path
import numpy as np
import shapely as sh
from paris_galeries_survey import Arcade, DATA, DIGEST, TRACES
from paris_halles import Overlay, ROOT, VERTEX, nearby, encode
from paris_halles_mesh import Mesh, ZINC, STONE
from paris_guichets_sol import recut

# Verified against the LAST mesh for each district (15465 was rebuilt by Roofer).
INPUTS = {
    15465: "7dc4c2bafae2cf3b6512bb29cddd81445289fc7317dba042c8c715fe98e063a7",
    15503: "390979a19fd33e40b634b54fe022c622efbdcaf3aae3f559f5599ff6ddccffa6",
    15539: "daf0f3a3081f9d8383cd06dba16f30c9df9aaa9f028220a66c3e87ab18bb7315",
    9613: "c302466ee4f48c38378daee9e01c620e94e181f8f0003ae0bdb4c211862a1322",
    11775: "6a65df55eb818a1a8ddaf9bb6daa6c401e505969112ca1e0b0623ff11c7456ec",
    52988: "d4af5f460161a8c1f88b37183d2c4e2032828b50975e6761d6b71208b294c3a3",
    53115: "051180c69579acff31f650cbd03bfb224850a8a329043982d3fa5384ef9a04fc",
    53242: "c2c99f276fbbf7a37c72dfe669114d789d4cd435b54328b1280c848232bf2165",
}


def divide(poly, field):
    """Split in barycentric space to retain UVs even on a vertical gable."""
    inside, outside = [], []
    a = poly[-1]
    da = a @ field
    for b in poly:
        db = b @ field
        if (da < 0) != (db < 0):
            p = a + (b - a) * (da / (da - db))
            inside.append(p)
            outside.append(p)
        (inside if db >= 0 else outside).append(b)
        a, da = b, db
    return inside, outside


def trim(face, fields, lining=None):
    inside = list(np.eye(3))
    kept = []
    for field in fields:
        inside, other = divide(inside, field)
        if len(inside) < 3:
            return [face]
        for j in range(2, len(other)):
            weights = np.array([other[0], other[j - 1], other[j]])
            cut = face.copy()
            for key in ("p", "uv"):
                cut[key] = weights @ face[key]
            a, b, c = cut["p"].astype(float)
            if np.linalg.norm(np.cross(b - a, c - a)) > 1.0e-6:
                kept.append(cut)
    if lining and face["id"][0] == 10:
        # Seal every exposed roof edge down to the new curb, including
        # triangular drops at the transition from a mansard to a flat deck.
        g, base = lining
        for a, b in zip(inside, inside[1:] + inside[:1]):
            if any(max(abs(a @ k), abs(b @ k)) < 1e-6 for k in fields):
                (x, y, z), (xx, yy, zz) = np.array([a, b]) @ face["p"]
                if np.hypot(xx - x, zz - z) > 0.0005:
                    g.quad((x, z, y), (xx, zz, yy), (xx, zz, base), (x, z, base), ZINC)
    return kept


def openings(mesh, index, arcs, lining):
    change = {}
    for f in arcs:
        # Roof slots are on the straight section only. Evaluate its line
        # unbounded so clipping a triangle crossing the bend stays affine.
        a, b = f.glass
        s, t = f.stations[1:] if f.cerf else f.stations[:2]
        u, v = np.moveaxis(f.frame.local(mesh["p"][:, :, ::2]), -1, 0)
        v -= f.shift(s) + (u - s) * (f.shift(t) - f.shift(s)) / (t - s)
        fields = [u - a, b - u, v + 1.50, 1.50 - v]
        for k in np.flatnonzero(np.all(np.max(fields, axis=2) >= 0, axis=0)):
            face = mesh[k]
            if face["id"][0] not in (10, 15, 16, 27) or face["p"][:, 1].min() < 12:
                # AABB can also select street walls far from the actual opening.
                if sh.Polygon(np.stack([u[k], v[k]], 1)).intersects(
                    sh.box(a, -1.5, b, 1.5)
                ):
                    raise ValueError(f"Unexpected surface {index} / {k}")
                continue
            parts = trim(
                face, [field[k] for field in fields], (lining, f.ridge - f.rise)
            )
            if len(parts) != 1 or not np.array_equal(parts[0], face):
                change[k] = parts
        for end, (block, k) in enumerate(f.ends):
            if index != block:
                continue
            edge = mesh[k]["p"][:2, ::2]
            (x, z), (xx, zz) = f.frame.local(edge)
            slope = (xx - x) / (zz - z)
            centre = f.stations[-1] * end
            v0 = f.shift(centre)
            # Continue the final bay obliquely to the existing frontage.
            side = (f.shifts[end + 1] - f.shifts[end]) / (
                f.stations[end + 1] - f.stations[end]
            )
            origin = (x + slope * (v0 - z - side * centre)) / (1 - slope * side)
            f.portals[end] = (origin, slope / (1 - slope * side))
            for n in (k, k + 1):
                face = mesh[n]
                along, across = f.frame.local(face["p"][:, ::2]).T
                across -= v0 + side * (along - centre)
                change[n] = trim(
                    face,
                    [
                        across + 1.5,
                        1.5 - across,
                        f.floor(origin) + f.soffit - face["p"][:, 1],
                    ],
                )
    print("Masonry", index, len(change), "faces cut")
    return np.concatenate(
        [
            np.delete(mesh, list(change), 0),
            np.array([face for part in change.values() for face in part], dtype=VERTEX),
        ]
    )


def clear_doors(patch, arcs):
    from paris_montorgueil import MarketGround

    bounds = (4299, -880, 4492, -803)
    base = {
        i: (size, m)
        for i, l, _, size, _, m in nearby(ROOT, bounds, include_relief=False)
        if i in INPUTS
    }
    ground = MarketGround(
        [
            patch.terrain(i, size, b, m)[-1]
            for i, l, _, size, b, m in nearby(ROOT, bounds, include_relief=False)
            if not l
        ]
    )
    lining = Mesh(lambda p: p)
    for i, digest in INPUTS.items():
        if i in patch.structures:
            mesh = patch.building(i)
        elif i in patch.accessories:
            source, at, count, length, _, detail = patch.accessories[i]
            with source.open("rb") as file:
                file.seek(at)
                mesh = np.frombuffer(
                    zlib.decompress(file.read(length)), VERTEX
                ).reshape(count, 3)
        else:
            length, mesh = base[i]
        if hashlib.sha256(mesh).hexdigest() != digest:
            raise ValueError(f"Check predecessor at {i}")
        if i in (15465, 15503, 15539):
            result = openings(mesh, i, arcs, lining)
            if i in patch.structures:
                patch.rebuild_structure(i, result)
            else:
                patch.replace(i, len(mesh), length, 1, 0, result)
        elif i in (9613, 11775):
            # Two striped awnings on rue Saint-Denis. Preserve their far
            # ends and shorten only the fabric in front of the openings.
            result = mesh.copy()
            for f, k, target in [(arcs[0], 20, 2.14), (arcs[1], 12, 2.06)]:
                p = result["p"][k : k + 2, :, ::2]
                uv = f.frame.local(p)
                near = uv[:, :, 1] < 2
                uv[near, 0] += (target - uv[near, 1]) * (0.14358 if f.cerf else 0.0184)
                uv[near, 1] = target
                p[:] = f.frame.world(uv)
            patch.replace(i, len(mesh), length, 2, 0, result)
        else:
            # Slide the entire café (including its two LODs) along the
            # same Dussoubs wall. Keep the street plaque and adjacent lots.
            result = mesh.copy()
            u, v = arcs[0].frame.local(mesh["p"][:, :, ::2]).mean(1).T
            take = (abs(u) < 2) & (v < 1) & (v > -5.2)
            if take.sum() != {52988: 670, 53115: 330, 53242: 162}[i]:
                raise ValueError("Unexpected café")
            p = result["p"][take]
            before = p[:, :, ::2].reshape(-1, 2).astype(float)
            after = before + np.array([0.29462408, -0.95561323]) * 2.34
            p[:, :, ::2] = after.reshape(-1, 3, 2)
            p[:, :, 1] += (ground.sample(after) - ground.sample(before)).reshape(-1, 3)
            result["p"][take] = p
            if i in patch.structures:
                patch.rebuild_structure(i, result)
            else:
                patch.records[i] = (count, length, *encode(258, detail, result))
    patch.add(lining)


class Paving:
    """Replace the real ground. Chamfer the threshold and keep both tile seams."""

    def __init__(self, arcs):
        self.arcs = arcs
        extents = []
        lines = []
        for f in arcs:
            a, b = f.portals[0][0], f.portals[1][0]
            m = f.stations[1]

            def path(v, offset=0):
                return [(a - 0.46 + offset, v), (m, v), (b + 0.46 - offset, v)]

            outer = sh.Polygon(f.world(path(-1.78) + path(1.78)[::-1]))
            inner = sh.Polygon(f.world(path(-1.51, 0.45) + path(1.51, 0.45)[::-1]))
            extents.append(outer)
            lines.extend(
                [
                    outer.boundary,
                    inner.boundary,
                    sh.LineString(f.world([(m, -1.78), (m, 1.78)])),
                ]
            )
            # Real diamond and double border insets, clipped to each bay.
            for sign in (-1, 1):
                for v in (1.14, 1.2, 1.36):
                    lines.append(sh.LineString(f.world(path(sign * v, 0.45))))
            pitch = 1.14 if f.cerf else 1.52
            for u in np.arange(a + 1.5, b - 1, pitch):
                for v in (-0.76, 0, 0.76):
                    r = 0.33 if f.cerf else 0.105
                    if not f.cerf and v:
                        continue
                    lines.append(
                        sh.Polygon(
                            f.world([(u - r, v), (u, v - r), (u + r, v), (u, v + r)])
                        ).boundary
                    )
            f.extent = outer
            f.inner = inner
        self.extent = sh.union_all(extents)
        self.edges = sh.union_all(lines)

    def profile(self, coords, initial):
        for f in self.arcs:
            hit = sh.contains_xy(f.extent, *coords.T)
            d = sh.distance(sh.points(coords[hit]), f.extent.boundary)
            u = f.local(coords[hit])[:, 0]
            initial[hit] += np.minimum(1, d / 0.25) * (f.floor(u) - initial[hit])
        return initial

    def label(self, coords, mesh):
        for f in self.arcs:
            sel = sh.contains_xy(f.inner, *coords.mean(1).T)
            uv = f.local(coords[sel])
            u, v = uv.mean(1).T
            a = f.portals[0][0]
            pitch = 1.14 if f.cerf else 1.52
            du = abs((u - a - 1.5 + pitch * 0.5) % pitch - pitch * 0.5)
            v = abs(v)
            dark = (v > 1.14) & (v < 1.20)
            if f.cerf:
                dark |= (
                    (du + np.minimum(v, abs(v - 0.76)) < 0.33)
                    & (u > a + 1)
                    & (u < f.portals[1][0] - 0.7)
                )
            else:
                dark |= (du + v < 0.105) & (u > a + 1) & (u < f.portals[1][0] - 0.7)
            mesh["id"][sel] = 0
            mesh["tag"][sel] = 0
            mesh["rgb"][sel] = np.where(
                dark[:, None],
                (75, 72, 76) if f.cerf else (143, 79, 56),
                np.where(
                    (v > 1.36)[:, None],
                    (161, 136, 104),
                    (237, 226, 205) if f.cerf else (225, 201, 158),
                ),
            )[:, None, :]
            mesh["uv"][sel] = uv


def galleries(patch):
    data = json.loads(DATA.read_text())
    if data["sha256"] != DIGEST:
        raise ValueError("Check survey")
    arcs = [Arcade(0), Arcade(1)]
    for f, d in zip(arcs, data["sections"], strict=True):
        if (d["way"], d["axis"]) != (
            f.way,
            [list(p) for p in TRACES[int(not f.cerf)][1]],
        ):
            raise ValueError("Check OSM axes")
        f.low, f.high = d["west"]["y"], d["east"]["y"]
        f.ridge = d["ridge"]["y"]
        f.rise = 1.38 if f.cerf else 1.26
        f.soffit = 5.28 if f.cerf else 4.65
        f.ends = (
            [(15465, 426), (15503, 189)] if f.cerf else [(15503, 631), (15539, 542)]
        )
        f.portals = [None, None]
    clear_doors(patch, arcs)
    for f in arcs:
        print(f.portals)
    recut(
        ROOT,
        patch,
        Paving(arcs),
        np.asarray,
        np.asarray,
        "Deux galeries",
        materials=(5, 36),
    )
    return arcs


def current():
    header = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([a-z]+\.ikh)"', header.split("districtFiles{")[1].split("};")[0]
    )
    previous = order[: order.index("montorgueil.ikh") + 1]
    return Overlay(ROOT, previous)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", required=True, type=Path)
    opt = cli.parse_args()
    patch = current()
    arcs = galleries(patch)
    from paris_galeries_detail import gallery

    for f in arcs:
        patch.add(gallery(f), limit=2400)
    from paris_bourse_sol import build as bourse

    bourse(ROOT, patch)
    from paris_montmartre_sud import build as fronts
    from paris_montmartre_sol import build as street

    fronts(ROOT, patch)
    street(ROOT, patch)
    patch.save(opt.out)
