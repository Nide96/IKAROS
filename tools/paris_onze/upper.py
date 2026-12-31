"""Upper storeys on exposed fronts. Avoid existing trim sections and balconies."""

import sys, csv, struct, random
from pathlib import Path
from collections import defaultdict, Counter
import numpy as np
import shapely as sh
from scipy.spatial import cKDTree
from paris_architecture import ROOT, INDEX
from paris_halles import nearby, split
from paris_halles_mesh import Mesh


LIMESTONE = (8, (211, 198, 174))
CHALK = (8, (225, 214, 188))
MARL = (8, (172, 152, 129))
IRON = (32, (42, 50, 54))
ZINC = (0, (98, 111, 125))
SLATE = (0, (70, 81, 91))
CLAY = (8, (164, 96, 66))
PALE = (8, (206, 184, 158))
NEAR = 57
MID = 133
EAVE = 189


def existing(bounds):
    with (ROOT / "modenatures.ikd").open("rb") as f:
        _, n = struct.unpack("<4sI", f.read(8))
        faces = []
        for k, count, size, x, y, z, u, H, v in INDEX.iter_unpack(
            f.read(n * INDEX.size)
        ):
            if u > bounds[0] - 25 and x < bounds[2] + 25 and v > bounds[1] - 25 and z < bounds[3] + 25:
                faces.append(((x + u) / 2, (z + v) / 2))
    balcony = []
    for i, k, d, size, b, q in nearby(ROOT, bounds, include_relief=False):
        if k != 2:
            continue
        rail = q["p"][q["id"][:, 0] == 24]
        if len(rail):
            balcony.extend(rail.mean(1))
    return cKDTree(faces), cKDTree(balcony)


def chimney(g, at, roof, y0, gen):
    # Barycentric evaluation of the packed zinc triangles. Reject ridges
    # crossing this chimney, gables and neighbouring roofs of another height.
    x, z = at
    ids = roof[0].query(sh.Point(x, z), predicate="intersects")
    if not len(ids):
        return False
    p = roof[1][ids]
    a, b, c = p[:, 0], p[:, 1], p[:, 2]
    n = np.cross(b - a, c - a)
    heights = a[:, 1] - (n[:, 0] * (x - a[:, 0]) + n[:, 2] * (z - a[:, 2])) / n[:, 1]
    h = max(heights)
    if not y0 - 0.3 < h < y0 + 5.4:
        return False
    top = h + gen.uniform(1.05, 1.77)
    g.box(
        x - 0.48,
        z - 0.25,
        x + 0.48,
        z + 0.25,
        h - 0.84,
        top,
        gen.choice((PALE, CLAY, MARL)),
        EAVE,
    )
    g.box(
        x - 0.54, z - 0.31, x + 0.54, z + 0.31, top - 0.12, top + 0.085, LIMESTONE, EAVE
    )
    for i in (-0.31, 0, 0.31):
        g.post(
            (x + i, z), 0.106, top + 0.073, top + gen.uniform(0.26, 0.55), CLAY, MID, 6
        )
    return True


def generate(folder, patch, bounds, rows, within, destination):
    old, balcony = existing(bounds)
    roofs = []
    for k, q in rows(ROOT, patch):
        if k == 1:
            take = (q["id"][:, 0] == 10) & (q["n"][:, 0, 1] > 65)
            if take.any():
                roofs.append(q["p"][take])
    roof = np.concatenate(roofs).astype(float)
    index = sh.STRtree(sh.polygons(roof[:, :, ::2]))
    trees = cKDTree(np.load(folder / "trees.npy")[:, ::2])
    stats = Counter()
    avenues = Counter()
    data = defaultdict(list)
    chimney_pos = []
    for line in csv.DictReader(open(folder / "faces.csv")):
        r = {k: float(v) for k, v in line.items() if k != "nom"}
        a = np.array([r["x0"], r["z0"]])
        b = np.array([r["x1"], r["z1"]])
        n = np.array([r["nx"], r["nz"]])
        m = (a + b) * 0.5
        w = np.linalg.norm(b - a)
        t = (b - a) / w
        if not within(m) or not r["compatible"] or not 5.2 < w < 44:
            continue
        y = r["base"]
        top = r["haut"]
        floors = round(r["etages"])
        bays = round(r["baies"])
        if bays < 2 or floors < 3 or floors > 9 or not 2.45 < (top - y) / floors < 5.4:
            continue
        if old.query(m + n * 0.32)[0] < 1.25:
            stats["prior"] += 1
            continue
        rng = random.Random(round(a[0] * 10) * 100000 + round(a[1] * 10))
        interval = (top - y) / floors
        pitch = w / bays
        style = int(r["style"]) & 15
        modern = style in (4, 5, 6)
        brick = style in (3, 8)
        limestone = (
            rng.choice([CHALK, LIMESTONE, PALE])
            if not modern
            else rng.choice([ZINC, LIMESTONE])
        )
        upper = Mesh(lambda p: p @ np.array([t, n]) + a)

        def band(left, right, height, rise, depth, mat=limestone, lod=MID):
            upper.box(
                left, -0.046, right, depth, height, height + rise, mat, lod, bottom=True
            )

        band(0.05, w - 0.05, top - 0.294, 0.187, 0.269, limestone, EAVE)
        band(
            0.036, w - 0.036, top - 0.106, 0.114, 0.373, ZINC if modern else CHALK, EAVE
        )
        if floors >= 5 and not modern:
            band(0.165, w - 0.165, top - 0.39, 0.086, 0.173, MARL, MID)
        broad = line["nom"].startswith(("Avenue", "Boulevard"))
        rail = (
            floors >= 4 and not modern and not brick and (broad or rng.random() < 0.54)
        )
        for f in range(1, floors):
            H = y + f * interval
            if H < max(r["h0"], r["h1"]) + 3.68:
                continue
            depth = 0.78 if f == 2 else 0.59
            pts = np.linspace(a + t * 0.8, b - t * 0.8, max(3, int(w))) + n * 0.43
            if (
                rail
                and f in (2, floors - 1)
                and not (
                    balcony.query(
                        np.column_stack(
                            (pts[:, 0], np.full(len(pts), H + 0.94), pts[:, 1])
                        )
                    )[0]
                    < 2.18
                ).any()
                and trees.query(pts)[0].min() > 1.76
            ):
                h = H + min(0.348, 0.122 * interval)
                band(0.285, w - 0.285, h - 0.198, 0.185, depth, limestone)
                band(0.248, w - 0.248, h - 0.071, 0.071, depth + 0.045, CHALK)
                for hh in (0.124, 0.823, 0.968):
                    upper.beam(
                        (0.346, depth - 0.044, h + hh),
                        (w - 0.346, depth - 0.044, h + hh),
                        0.055,
                        IRON,
                        MID,
                    )
                    for x in (0.346, w - 0.346):
                        upper.beam(
                            (x, 0, h + hh),
                            (x, depth - 0.044, h + hh),
                            0.048,
                            IRON,
                            NEAR,
                        )
                for j, u in enumerate(
                    np.linspace(0.346, w - 0.346, max(3, round(w / 0.176)))
                ):
                    k = 0.024 if j % 7 else 0.036
                    upper.wall(
                        (u - k, depth - 0.044),
                        (u + k, depth - 0.044),
                        h,
                        h + 0.965,
                        IRON,
                        NEAR,
                    )
                for u in np.linspace(0.59, w - 0.59, bays + 1):
                    band(
                        u - 0.095,
                        u + 0.095,
                        h - 0.429,
                        0.257,
                        depth * 0.763,
                        limestone,
                        NEAR,
                    )
                stats["balconies"] += 1
            elif f == 2 or f == floors - 1 or (not brick and f % 2 == 1):
                band(0.072, w - 0.072, H - 0.043, 0.104, 0.118, limestone, MID)
            if modern or not 1.75 < pitch < 4.2 or w > 29:
                continue
            for j in range(bays):
                cx = (j + 0.5) * pitch
                w2 = pitch * (0.289 if not brick else 0.30)
                H1 = H + interval * (0.136 if not brick else 0.162)
                H2 = H + interval * (0.884 if not brick else 0.847)
                band(cx - w2, cx + w2, H1 - 0.063, 0.092, 0.183, limestone, NEAR)
                upper.wall(
                    (cx - w2, 0.044), (cx + w2, 0.044), H2, H2 + 0.113, limestone, NEAR
                )
                if f in (2, 3) and not brick:
                    band(
                        cx - w2 - 0.042,
                        cx + w2 + 0.042,
                        H2 + 0.115,
                        0.102,
                        0.164,
                        limestone,
                        NEAR,
                    )
        for layer, d, q in upper.emit():
            data[d].append(q)
        stats["faces"] += 1
        avenues[line["nom"]] += 1
        if not modern and rng.random() < 0.57:
            pt = a + t * rng.uniform(0.96, 1.72) - n * rng.uniform(1.33, 2.85)
            if any(np.sum((p - pt) ** 2) < 12 for p in chimney_pos[-45:]):
                continue
            stack = Mesh(lambda p: p)
            if chimney(stack, pt, (index, roof), top, rng):
                chimney_pos.append(pt)
                stats["stacks"] += 1
                for _, d, q in stack.emit():
                    data[d].append(q)
    for d, groups in sorted(data.items()):
        q = np.concatenate(groups)
        print(d, len(q), flush=True)
        tiles = np.floor(q["p"][:, :, ::2].mean(axis=1) / 98).astype(int)
        addr = 1000 * tiles[:, 0] + tiles[:, 1]
        order = np.argsort(addr, kind="stable")
        for group in np.split(order, np.flatnonzero(np.diff(addr[order])) + 1):
            for part in split(q[group], 5200):
                patch.replace(patch.next, 0, 0, 2, d, part)
                patch.next += 1
    print(stats, avenues, flush=True)
    assert len(patch.records) <= 2048
    patch.save(ROOT / destination)


def build(folder):
    from venues import prior
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "paris_onze_axes"))
    from terrain import within
    from fronts import BOX, rows
    generate(folder, prior(), BOX, rows, within, "voltaire.ikh")


if __name__ == "__main__":
    build(Path(sys.argv[1]))
