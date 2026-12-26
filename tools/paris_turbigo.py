"""Rebuild the fan stairs between rue de Turbigo and the Halles terrace.

Coordinates run west to east on each nosing. OSM ways, IGN sections and
the compromise at the existing building corners are in docs/v85/turbigo.md.
"""

from itertools import pairwise

import numpy as np
import shapely as sh
from paris_bourse_sol import bushes
from paris_champs_sol import planes
from paris_halles import nearby
from paris_halles_mesh import FAR, IRON, LIME, MID, TRIM, Mesh
from paris_industrial import STEEL

TILE = 1712
STREET, LANDING, TERRACE = 7.40, 9.06, 10.42
# Top and bottom corners shared by three sectors. Keep the two eastern
# rails a hand's breadth away from the packed facade of building 15420.
LOW = [(4132.17, -668.48), (4133.92, -673.30), (4145.79, -677.27), (4150.75, -675.36)]
MIDDLE = [(4135.71, -667.31), (4137.04, -670.29), (4145.86, -672.99), (4148.04, -672.12)]
HIGH = [(4138.83, -666.50), (4140.09, -669.81), (4145.85, -671.77), (4147.67, -671.13)]
TOP = [(4141.57, -665.99), (4142.43, -667.51), (4145.90, -668.58), (4146.74, -668.29)]
# Keep the rear apron against both oblique walls. Access to the service
# stair ends at a locked gate (node 5913301998), outside the public fan.
BACK = [(4146.49, -667.13), (4150.15, -665.96), (4149.12, -663.07), (4141.50, -665.62)]
SIDE = [(4138.0, -665.93), (4137.06, -662.84), (4134.54, -663.77)]
GRANITE = (36, (181, 175, 167))
PAVER = (36, (161, 157, 150), 6)
EDGE = (21, (118, 111, 103))
RUBBER = (0, (70, 67, 62))
BRASS = (0, (202, 178, 112))


def rail(g, a, b, low, high):
    """Continuous handrail with a short level return at both ends."""
    u = np.subtract(b, a)
    u /= np.linalg.norm(u)
    for t in (0.0, 0.5, 1.0):
        x, z = np.add(a, np.subtract(b, a) * t)
        y = low + (high - low) * t
        g.beam((x, z, y - 0.04), (x, z, y + 0.91), 0.046, IRON, FAR)
    g.beam((*a, low + 0.91), (*b, high + 0.91), 0.064, STEEL, FAR)
    for p, h, d in ((a, low, -1), (b, high, 1)):
        tip = np.add(p, u * 0.15 * d)
        g.beam((*p, h + 0.91), (*tip, h + 0.91), 0.064, STEEL, FAR)
        g.beam((*tip, h + 0.91), (*tip, h + 0.79), 0.064, STEEL, FAR, ends=True)


def flight(floor, g, edge, start, end, low, high, n):
    """Share the exact tread vertices across both bends in the stonework."""
    rows = np.linspace(start, end, n + 1)
    y = np.linspace(low, high, n + 1)
    for col in (0, -1):
        for p, h in zip(rows[:, col], y, strict=True):
            edge[tuple(p)] = h
    for j, (front, back) in enumerate(pairwise(rows)):
        for k in range(3):
            a, b = front[k : k + 2]
            c, d = back[k : k + 2]
            floor.slab(sh.Polygon([a, b, d, c]), y[j + 1], GRANITE)
            g.wall(a, b, y[j], y[j + 1], EDGE)
            # Narrow, inset slip-resistant strips follow the broken nosing.
            strip = [
                a + (c - a) * 0.06,
                b + (d - b) * 0.06,
                b + (d - b) * 0.145,
                a + (c - a) * 0.145,
            ]
            g.quad(*[(*p, y[j + 1] + 0.005) for p in strip], RUBBER, TRIM)
        # Close the triangular gaps between the sloping kerb and each step.
        for k in ((-1,) if low == STREET else (0, -1)):
            g.tri((*front[k], y[j]), (*front[k], y[j + 1]), (*back[k], y[j + 1]), EDGE)
    for a, b in zip(start, end, strict=True):
        rail(g, a, b, low, high)
    if low == STREET:
        # Split the widest bay without placing a post on OSM way 626349259.
        a, b = [np.add(s[1], np.subtract(s[2], s[1]) * 0.34) for s in (start, end)]
        rail(g, a, b, low, high)
    return [tuple(p) for p in rows[:, 0]], [tuple(p) for p in rows[:, -1]]


def planter(floor, g, edge, left):
    """Turn the two terraces of jardinière Saint-Eustache into real ground."""
    rng = np.random.default_rng(1047716917)
    a, b = (4131.61, -666.80), (4130.99, -664.94)
    c, d = (4126.30, -668.55), (4125.7, -666.7)
    edge.update({a: 7.53, b: 8.14, c: 7.54, d: 7.75})
    low, high = 8.41, 9.36
    for outline, level in (([c, a, b, d], low), ([a, *left, SIDE[-1], b], high)):
        bed = sh.Polygon(outline)
        floor.slab(bed, level, (31, (74, 96, 55), 22))
        bushes(g, bed, level, rng)

    def wall(p, q, yp, yq, h):
        g.quad((*p, yp), (*q, yq), (*q, h), (*p, h), EDGE)

    for line, level in (([b, d, c, a], low), ([a, left[0]], high), ([left[-1], SIDE[-1], b], high)):
        for p, q in pairwise(line):
            wall(p, q, edge[p], edge[q], level)
    wall(a, b, low, low, high)
    for p, q in pairwise(left):
        # The true edge of each tread, not a ramp through the step noses.
        wall(p, q, edge[q], edge[q], high)
    for line, h in (([b, d, c, a], low), ([a, left[0], left[-1], SIDE[-1], b, a], high)):
        for p, q in pairwise(line):
            g.beam((*p, h), (*q, h), 0.13, LIME, MID, 0.12)
    return [b, d, c, a]


def kerb(area, edge, mesh):
    """Carry the adjoining street material and its metric UVs up to the steps."""
    fill = Mesh(lambda p: p)
    fill.slab(area, lambda x, z: edge[x, z], PAVER)
    ((_, _, packed),) = fill.emit()
    xz = mesh["p"][:, :, ::2].astype(float)
    uv = packed["p"][:, :, ::2].astype(float)
    match = sh.STRtree(sh.polygons(xz)).nearest(sh.points(uv.mean(1)))
    for key in ("id", "rgb", "tag"):
        packed[key] = mesh[key][match]
    for axis in (0, 1):
        m = planes(xz, mesh["uv"][:, :, axis].astype(float))[match]
        packed["uv"][:, :, axis] = (uv * m[:, None, :2]).sum(2) + m[:, 2:3]
    return packed


def recut(mesh):
    floor, g = Mesh(lambda p: p), Mesh(lambda p: p)
    edge = {p: h for line, h in ((LOW, STREET), (SIDE, LANDING), (BACK, TERRACE)) for p in line}
    left, right = flight(floor, g, edge, LOW, MIDDLE, STREET, LANDING, 12)
    l2, r2 = flight(floor, g, edge, HIGH, TOP, LANDING, TERRACE, 9)
    apron = sh.Polygon([*MIDDLE, *reversed(HIGH), *SIDE])
    floor.slab(apron, LANDING, PAVER)
    floor.slab(sh.Polygon([*TOP, *BACK]), TERRACE, GRANITE)
    # Tactile strip above the central upper flight, as mapped in OSM.
    a, b = map(np.asarray, TOP[1:3])
    norm = np.array([0.295, 0.955])
    strip = [a + 0.28 * norm, b + 0.28 * norm, b + 0.57 * norm, a + 0.57 * norm]
    g.slab(sh.Polygon(strip), TERRACE + 0.005, BRASS, TRIM)
    garden = planter(floor, g, edge, left)
    footprint = sh.Polygon([*LOW[:-1], *right, *r2, *BACK, *l2[::-1], *SIDE, *garden])
    faces = sh.polygons(mesh["p"][:, :, ::2].astype(float))
    cut = sh.intersects(faces, footprint.buffer(0.36))
    area = sh.union_all(faces[cut])
    if not isinstance(area, sh.Polygon) or not area.contains(footprint):
        raise ValueError("Check stair footprint on rue de Turbigo")
    # Keep the neighbouring vertices, including their heights, bit-identical.
    old = {(x, z): h for x, h, z in mesh["p"][cut].reshape(-1, 3).astype(float)}
    edge.update(old)
    rim = kerb(area.difference(footprint), edge, mesh[cut])
    ((_, _, packed),) = floor.emit()
    joined = np.concatenate([mesh[~cut], rim, packed])
    triangles = sh.polygons(joined["p"][:, :, ::2].astype(float))
    if (
        sh.union_all(triangles).symmetric_difference(sh.box(4096, -768, 4224, -640)).area > 1e-7
        or abs(sh.area(triangles).sum() - 128**2) > 1e-7
    ):
        raise ValueError("Gap or overlap in packed Turbigo surface")
    print(
        f"Turbigo: {int(cut.sum())} faces replaced on {area.area:.2f} m², {len(packed)+len(rim)} new floor triangles"
    )
    return joined, g


def build(root, patch):
    _, _, _, size, box, base = next(
        record
        for record in nearby(root, (4141, -675, 4142, -674), include_relief=False)
        if record[0] == TILE
    )
    size, _, mesh = patch.terrain(TILE, size, box, base)
    joined, g = recut(mesh)
    patch.replace(TILE, len(mesh), size, 0, 0, joined)
    patch.add(g)
