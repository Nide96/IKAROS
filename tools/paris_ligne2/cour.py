"""Lariboisière, boulevard side. Metres east and inwards from the NW corner.

The wall follows OSM 24026124, the service road 427961551 and the footway
1331498589. Keep the existing tree at (59,8.3). The stonework, paving joints
and ironwork are interpretations at flight scale, not a measured elevation.
"""

import numpy as np
import shapely as sh
from paris_beaubourg_frame import Frame
from paris_halles_mesh import FAR, IRON, LIME, MID, SHADE, STONE, Mesh

F = Frame(4534.01, -2946.94, -0.09945)
GRIT = (36, (151, 145, 132))
COURT = (36, (119, 118, 112))
LANE = (0, (78, 80, 83))
CURB = (21, (175, 172, 159))
RAIL = (32, (46, 63, 64))


def court(ground):
    mesh = Mesh(F.world)

    def height(u, v):
        return ground.height(*F.world((u, v)))

    # Split the thin overlays on the actual terrain edges so a painted edge
    # cannot float or disappear where the relief slopes down to the court.
    pieces = []
    for a, ab, ac, _ in ground.by_cell.values():
        p = F.local(np.stack((a, a + ab, a + ac), axis=1)[:, :, ::2])
        keep = (p.max(1) >= (40, -3)).all(1) & (p.min(1) <= (107, 39)).all(1)
        pieces.extend(sh.polygons(p[keep]))
    index = sh.STRtree(pieces)

    def dress(shape, offset, mat, reach=FAR):
        for i in sorted(index.query(shape, predicate="intersects")):
            part = pieces[i].intersection(shape)
            for poly in sh.get_parts(part):
                if poly.area > 0.0001:
                    mesh.slab(poly, lambda u, v: height(u, v) + offset, mat, reach)

    # The covered wings are already in the city mesh. Only the exposed
    # courtyard and a strip of pavement between the wings need dressing.
    edge = sh.Polygon(
        [
            (49.84, 0.1),
            (102, 0.1),
            (102, 5.85),
            (99.43, 5.31),
            (91.6, 33.2),
            (48.2, 20.25),
            (45.03, 30.15),
            (41, 28.9),
        ]
    )
    route = sh.LineString([(103.0, 3.25), (52.1, 3.74), (41.0, 38.0)])
    lane = route.buffer(2.36, quad_segs=5)
    pit = sh.box(57.34, 6.95, 60.72, 10.02)
    dress(edge.difference(lane).difference(pit), 0.031, COURT)
    dress(edge.intersection(lane), 0.031, LANE)
    dress(edge.intersection(lane.buffer(0.20).difference(lane)), 0.055, CURB, MID)
    dress(pit.buffer(0.20, join_style="mitre").difference(pit), 0.096, CURB, MID)
    dress(sh.box(46.0, -2.35, 101.0, 0.08), 0.036, GRIT)
    dress(sh.box(46.0, -2.49, 101.0, -2.35), 0.044, CURB)
    # A thin drain, a grating and pale edge stones along the service lane.
    dress(sh.box(62.1, 6.38, 95.0, 6.58), 0.062, IRON, MID)
    for u in (63.0, 78.0, 93.0):
        dress(sh.box(u, 6.26, u + 0.62, 6.70), 0.081, RAIL, MID)
        for x in np.arange(u + 0.05, u + 0.61, 0.095):
            dress(sh.box(x, 6.30, x + 0.046, 6.66), 0.091, SHADE, MID)

    # Faded stall lines and granite stops on the level apron only. Keep the
    # low spot near the tree and the eastward service exit clear.
    mark = (0, (186, 182, 161))
    for j in range(7):
        u = 76.4 + j * 2.58
        dress(sh.box(u - 0.045, 7.18, u + 0.045, 11.83), 0.049, mark, MID)
        dress(sh.box(u - 0.19, 7.08, u + 0.19, 7.18), 0.049, mark, MID)
        if j != 6:
            h = height(u + 1.29, 11.19)
            mesh.box(u + 0.55, 11.11, u + 2.03, 11.27, h - 0.15, h + 0.16, CURB, MID)
    # Protect the two corners of the service exit, leaving the central
    # pavement unobstructed. Recess the bases slightly into the slope.
    for u in (98.76, 104.30):
        h = height(u, -0.26)
        mesh.post((u, -0.26), 0.094, h - 0.10, h + 0.88, RAIL)
        mesh.post((u, -0.26), 0.106, h + 0.878, h + 0.954, LIME)

    # Follow the grade a bay at a time. Solid plinths and piers remain in
    # the collision layer even when the small metalwork is out of range.
    for j in range(11):
        u = 49.60 + j * 4.84
        y = height(u, 0.3)
        mesh.box(u - 0.245, 0.0, u + 0.245, 0.58, y - 0.34, y + 2.42, STONE)
        mesh.box(u - 0.30, -0.05, u + 0.30, 0.63, y + 2.42, y + 2.55, LIME)
        mesh.box(u - 0.28, -0.037, u + 0.28, 0.617, y - 0.25, y + 0.38, SHADE, MID)
        if j == 10:
            break
        a, b = u + 0.225, u + 4.615
        h = (y + height(u + 4.84, 0.3)) * 0.5
        mesh.box(a, 0.12, b, 0.48, h - 0.36, h + 0.91, STONE)
        mesh.box(a, 0.047, b, 0.553, h + 0.91, h + 1.04, LIME)
        mesh.box(a, 0.065, b, 0.535, h - 0.32, h + 0.29, SHADE, MID)
        for level in (1.22, 2.08):
            mesh.box(
                a, 0.208, b, 0.263, h + level, h + level + 0.066, RAIL, bottom=True
            )
        for k in range(19):
            x = a + (k + 0.5) * (b - a) / 19
            w = 0.039 if k == 9 else 0.022
            mesh.box(x - w, 0.26, x + w, 0.31, h + 1.026, h + 2.244, RAIL, MID)
    return mesh
