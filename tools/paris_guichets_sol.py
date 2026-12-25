"""Guichets du Louvre. Join the bridge, the Place du Carrousel and rue de Rivoli.

Metric control points reduced from Ville de Paris (bordures de trottoir,
passages piétons), OSM way axes and IGN LiDAR HD ground returns. The open
ends match the existing roundabout, deck and street atlas. The two sets of
refuges follow the piers and retain the original municipal lamps.

The paving replaces the original ground faces. The flight collision grid,
the visible surface and the streamed terrain all use the same triangles.
"""
import numpy as np
import shapely as sh
from paris_carrousel import CURB, GRANITE, GUTTER, ROAD
from paris_champs_sol import STRIPES, area, clamp, planes, shell
from paris_halles import nearby

ORIGIN = np.array([3373.67832761, -436.02257082])
AXIS = np.array([.93369352, .35807319])
AXIS /= np.linalg.norm(AXIS)
FRAME = np.array([AXIS, AXIS[::-1] * [-1, 1]])
# Project the end of the actual deck (station -3 of paris_bridge_spans).
BRIDGE = np.array([-136.7147675, 175.83178735])
SKEW = .00222447


def local(xz):
    return (np.asarray(xz) - ORIGIN) @ FRAME.T


def world(st):
    return ORIGIN + np.asarray(st) @ FRAME


def seine():
    # The quay passes across the full width of the junction. The bridge
    # carriageway is 21 m wide between two 6 m footways at station -3.
    return sh.Polygon([
        (-148.05, 47), (-148.3, 56.17), (-149.06, 90.95), (-149.8, 98.91),
        (-151.81, 110.77), (-152.46, 117.71), (-152.08, 127.65),
        (-151.81, 142.85), (-152.08, 145.02), (-152.5, 146.48),
        (-153.81, 149.6), (-154.97, 150.63), (-156.41, 151.19),
        (-173, 151.93), (-185, 152.48), (-185, 167.6), (-166.44, 166.78),
        (-163.78, 167.22), (-161.23, 168.13), (-158.89, 169.46),
        (-153.72, 172.12), (-149.77, 173.65), (-148.23, 174.46),
        (-147.22, 175.8), (-147.21, 182), (-126.21, 182), (-126.21, 175.8),
        (-125.66, 174.24), (-124.49, 172.87), (-121.07, 170.72),
        (-114.84, 166.96), (-110.24, 164.95), (-105.28, 164.2),
        (-94, 163.24), (-84, 163.04), (-84, 151.16), (-94, 151.37),
        (-107.87, 149.16), (-119.27, 149.28), (-120.41, 148.98),
        (-121.38, 148.3), (-123.05, 145.77), (-124.15, 142.8),
        (-124.41, 127.65), (-125.32, 117), (-124.35, 56.18), (-123.47, 47),
    ], [
        # The central median continues the existing stone nose. It ends
        # before the split into three arches, leaving the fork open.
        [(-139.02, 48.88), (-138.3, 55.67), (-139.15, 95.12),
         (-138.92, 96.59), (-137.97, 98.16), (-136.78, 99.04),
         (-135.36, 99.46), (-133.52, 99.27), (-132.22, 98.57),
         (-131.24, 97.46), (-130.69, 96.09), (-129.79, 55.65), (-130.13, 48.88)],
        [(-146.61, 122.42), (-145.32, 127.65), (-145.06, 142.85),
         (-146.33, 146.1), (-146.08, 147.14), (-145.45, 147.97),
         (-144.55, 148.52), (-143.5, 148.64), (-142.5, 148.31),
         (-141.86, 147.76), (-141.25, 145.9), (-141.2, 142.85),
         (-141.46, 127.65), (-141.76, 122.13), (-142.09, 121.13),
         (-142.64, 120.49), (-144.22, 119.95), (-145.24, 120.19),
         (-145.93, 120.69), (-146.4, 121.39)],
        [(-134.61, 122.12), (-134.7, 127.65), (-134.43, 142.85),
         (-134.35, 146.08), (-133.92, 147.12), (-133.51, 147.63),
         (-132.59, 148.21), (-131.51, 148.35), (-129.92, 147.64),
         (-129.25, 146), (-131.0, 142.85), (-131.26, 127.65),
         (-129.83, 121.74), (-130.59, 120.3), (-132.3, 119.66),
         (-133.96, 120.42)],
    ])


def rivoli():
    # Four vehicle openings. The narrow throats follow the actual arch
    # axes, not a single line joining the two ends of rue de Rohan.
    return sh.Polygon([
        (-147.24, -47), (-144.6, -56.5), (-129.05, -107.01),
        (-127.44, -114.87), (-126.42, -122.83), (-125.97, -131.15),
        (-123.79, -151.6), (-123.95, -153.15), (-125.75, -156.41),
        (-126.94, -157.1), (-145, -157.74), (-160, -159.16),
        (-160, -171.94), (-151.2, -171.18), (-148.17, -171.32),
        (-141.6, -173.76), (-139.51, -174.24), (-137.05, -174.4),
        (-117.11, -172.44), (-116.14, -172.7), (-115.42, -173.48),
        (-114.63, -178), (-113.42, -182), (-113.16, -184), (-113.08, -188),
        (-101.21, -188), (-101.28, -184), (-100.93, -182.42), (-98.69, -179.9),
        (-98.22, -178), (-98.05, -172.68), (-97.58, -171.65),
        (-96.52, -170.81), (-95.25, -170.4), (-86.12, -169.44),
        (-84.31, -168.72), (-80.75, -165.64), (-78, -164.55),
        (-72, -164.01), (-72, -151.76),
        (-92.26, -153.7), (-93.63, -153.05), (-95.94, -150.15),
        (-96.32, -148.91), (-96.79, -128.86), (-97.18, -125.19),
        (-118.49, -56.36), (-122.56, -47),
    ], [
        [(-137.72, -49.38), (-134.35, -55.93), (-122.6, -93.6),
         (-121.56, -95.38), (-120.24, -96.39), (-118.24, -96.92),
         (-116.59, -96.7), (-114.8, -95.67), (-113.79, -94.35),
         (-113.26, -92.35), (-113.47, -90.71), (-124.39, -55.88), (-126.25, -49.38)],
        [(-122.48, -131.15), (-120.3, -151.6), (-120.13, -152.62),
         (-119.65, -153.52), (-118.7, -154.18), (-117.76, -154.18),
         (-116.57, -153.66), (-115.99, -152.56), (-115.83, -150.83),
         (-118.05, -130.34), (-119.01, -123.16), (-119.58, -122.09),
         (-120.8, -121.4), (-122.2, -121.54), (-123.27, -122.45),
         (-123.62, -123.81)],
        [(-114.23, -130.34), (-112.01, -150.83), (-111.87, -151.96),
         (-111.25, -153.09), (-110.43, -153.45), (-109.43, -153.18),
         (-109.07, -152.24), (-108.97, -150.43), (-110.04, -126.77),
         (-110.8, -122.07), (-111.92, -120.82), (-113.38, -120.53),
         (-114.57, -121), (-115.37, -121.99), (-115.58, -123.25)],
        [(-106.55, -126.77), (-105.48, -150.43), (-104.99, -151.51),
         (-103.61, -152.51), (-102.08, -152.75), (-101.08, -152.74),
         (-100.15, -152.21), (-99.71, -151.23), (-99.82, -148.91),
         (-100.29, -128.86), (-103.61, -120.5), (-104.72, -119.88),
         (-105.81, -119.96), (-106.71, -120.57), (-107.21, -121.73)],
        # Refuges separating the two existing streams on rue de Rivoli.
        [(-159, -164.22), (-140.58, -162.43), (-140.57, -162.73),
         (-159, -168.15)],
        [(-138.79, -161.4), (-139.3, -161.74), (-139.52, -162.49),
         (-139.15, -163.18), (-138.4, -163.42), (-124.41, -162.06),
         (-123.8, -161.71), (-123.56, -161.05), (-123.86, -160.32),
         (-124.59, -160.02)],
        [(-93.43, -158.05), (-93.11, -158.75), (-92.48, -158.95),
         (-86.22, -158.34), (-85.46, -157.98), (-85.38, -157.23),
         (-85.71, -156.48), (-86.34, -156.31), (-92.57, -156.94)],
        [(-82.48, -157.1), (-73, -156.31), (-73, -160.36), (-82.45, -157.4)],
    ])


# IGN LiDAR HD class 2, upper quay and road returns outside the arches.
# Inside the palace the grade interpolates between surveyed openings.
SOUTH = np.array([
    (49, 7.205), (55, 7.008), (68, 6.91), (81, 6.79), (100, 6.711),
    (115, 6.79), (125, 6.808), (145, 6.861), (148, 6.885), (155, 7.13),
    (163, 7.45), (171, 7.66), (BRIDGE[1], 7.7595), (176.56, 7.65), (177.3, 7.4),
])
NORTH = np.array([
    (49.7, 7.174), (56, 7.24), (90, 7.32), (100, 7.26), (119, 7.13),
    (126, 7.202), (151, 7.152), (160, 7.164), (169, 7.027), (178, 6.956),
])


def crossings():
    # Centre, length of the crossing, width and slope. Only the transverse
    # UV of tag 202 is used, so stripes follow the local kerbs rather than
    # a diagonal in the world frame. Longitudinal road markings are not
    # delegated to the Champs-Élysées shader.
    for s, t, length, width, slope in [
        (-135.8, 53.1, 27, 4.12, .0044), (-137.93, 145.1, 32, 2.98, -.017),
        (-136.71, 173.89, 32, 3.08, -SKEW), (-133.07, -53.07, 29, 4.03, .0044),
        (-110.75, -152.1, 31.7, 2.92, .094), (-107, -175.21, 19.2, 3.7, .07),
    ]:
        yield (s, t), (1, slope), length, width
    for s, t, length, width, slope in [
        (-162.39, 159.18, 19.2, 4.02, -.076),
        # Shift the surveyed east crossing 3.70 m east from s = -110.02
        # to clear the existing parking bay at (-111.21, 162.12).
        (-106.32, 157.04, 18.5, 4.08, -.003),
        (-131.85, -165.56, 18.34, 11.81, -.097),
        (-89.3, -161.62, 18.01, 4.09, -.096),
    ]:
        yield (s, t), (slope, 1), length, width

class Paving:
    def __init__(self):
        a, b = seine(), rivoli()
        self.road = sh.union_all([a, b])
        # Stop just outside the original +/-49.35 m Carrousel paving.
        # Approach tangents below are expressed in the *roundabout* frame.
        domain = sh.union_all([
            sh.Polygon([(-176, 48.826), (-95, 49.183), (-95, 178.6), (-176, 178.6)]),
            sh.Polygon([(-153, -49.816), (-78, -49.485), (-78, -184), (-153, -184)]),
        ])
        self.extent = domain.intersection(sh.union_all([
            shell(sh.Polygon(a.exterior), 3.12), shell(sh.Polygon(b.exterior), 3.12),
            sh.box(-166.9, 118.45, -109, 150.25),
            sh.box(BRIDGE[0] - 19, 170, BRIDGE[0] + 19, 178.6),
            sh.Polygon([(-138, -161), (-84.8, -156), (-84.8, -123.77), (-138, -118.64)]),
        ]))
        self.kerb = shell(self.road, .31)
        self.inner = shell(self.road, -.19)
        self.zebras = []
        for center, direction, length, width in crossings():
            axis = np.array(direction) / np.linalg.norm(direction)
            line = sh.LineString([center - axis * length / 2, center + axis * length / 2])
            stripe = line.buffer(width / 2, cap_style="flat")
            self.zebras.append((stripe, center, axis))
        ramps = sh.union_all([stripe for stripe, _, _ in self.zebras])
        self.recess = shell(ramps, .09)
        # One lip, bevelled by 5 cm for the height sampler, and dropped
        # kerbs at crossings. Keep all longitudinal grade changes in the
        # actual mesh, especially the start of the bridge at t = 175.83.
        edges = [g.boundary for g in (
            self.road, self.inner, self.kerb, self.extent, shell(self.road, .051),
            ramps, self.recess, shell(ramps, .88), shell(self.extent, -2.31),
        )]
        for t in np.r_[SOUTH[:, 0], -NORTH[:, 0], -52, 51, 174.93]:
            skew = SKEW if t > 171 else 0
            edges.append(sh.LineString([(s, t - skew * (s - BRIDGE[0])) for s in (-180, -72)]))
        self.edges = sh.union_all(edges).intersection(self.extent)
        for g in (self.road, self.extent, self.kerb, self.inner):
            sh.prepare(g)

    def profile(self, st, old):
        s, t = st.T
        pts = sh.points(st)
        # The crossfall on the old roundabout is about 9 mm per metre.
        # Remove it gradually before the deck and follow the turn to Rohan.
        station = t + SKEW * (s - BRIDGE[0]) * clamp((t - 171) / 3.5)
        south = np.interp(station, *SOUTH.T) - .00914 * (s + 135.87) * clamp((117 - t) / 68)
        north = np.interp(-t, *NORTH.T)
        north -= (.00914 - .0066 * clamp((-t - 50) / 55)) * (s + 133.94 - np.clip((-t - 50) * .28, 0, 23))
        grade = np.where(t > 0, south, north)
        drop = .18 + .82 * clamp(sh.distance(pts, self.recess) / .79)
        deck = clamp((station - 174.93) / (BRIDGE[1] - 174.93))
        distance = sh.distance(pts, self.road)
        lift = (.122 + .023 * deck) * clamp(distance / .051)
        grade += lift * np.maximum(drop, deck)
        # Hold the last 2.8 m inside the deck below the physical top,
        # without touching the bank or any of the original wet triangles.
        gain = clamp(sh.distance(pts, self.extent.boundary) / 2.31)
        # The old taper beyond the island was a temporary interpolation
        # to coarse terrain. Keep the end row, then follow the new slope.
        apron = (abs(t) < 54.) & (distance < .17)
        gain[apron] = clamp(gain[apron] * 38.)
        return old + sh.contains(self.extent, pts) * gain * (grade - old)

    def label(self, st, mesh):
        s, t = st.mean(axis=1).T
        active = sh.contains_xy(self.extent, s, t)
        road = active & sh.contains_xy(self.road, s, t)
        # Repeat the same setts, flagstones and metric UVs as the island.
        mesh["uv"][active] = (st[active] @ np.array([[1., -.004414], [.004414, 1.]])
                               + [136.1, -.243])
        for mask, material in [
            (active, GRANITE), (active & sh.contains_xy(self.kerb, s, t), CURB),
            (road, GUTTER), (road & sh.contains_xy(self.inner, s, t), ROAD),
        ]:
            mesh["id"][mask] = material[0]
            mesh["rgb"][mask] = material[1]
            mesh["tag"][mask] = material[2] if len(material) > 2 else 0
        for stripe, center, axis in self.zebras:
            mark = road & sh.contains_xy(stripe, s, t)
            mesh["id"][mark] = 5
            mesh["tag"][mark] = STRIPES
            mesh["uv"][mark, :, 0] = (st[mark] - center) @ axis


def boundary(mesh):
    """Unpaired edges, including elevation, after conversion to float32."""
    points = mesh["p"]
    ends = np.stack((points, np.roll(points, -1, axis=1)), axis=2).reshape(-1, 2, 3)
    a, b = ends[:, 0], ends[:, 1]
    flip = (a[:, 0] > b[:, 0]) | ((a[:, 0] == b[:, 0]) & (a[:, 2] > b[:, 2]))
    ends[flip] = ends[flip, ::-1]
    edges, count = np.unique(ends.reshape(-1, 6), axis=0, return_counts=True)
    if (count > 2).any():
        raise ValueError("Overlapping ground faces")
    return edges[count == 1]


def pave(source, patch):
    recut(source, patch, Paving(), local, world, "Guichets")


def recut(source, patch, plan, local, world, name, materials=(5,)):
    """Recut only the original street triangles in the active overlay."""
    tiles, pieces, owners = [], [], []
    for i, layer, _, size, bounds, mesh in nearby(
        source, sh.transform(plan.extent, world).bounds, include_relief=False
    ):
        if layer:
            continue
        size, bounds, mesh = patch.terrain(i, size, bounds, mesh)
        poly = sh.polygons(local(mesh["p"][:, :, ::2]))
        hit = sh.intersects(plan.extent, poly)
        if not hit.any():
            continue
        if not np.isin(mesh["id"][hit], materials).all() or mesh["p"][hit, :, 1].min() <= .01:
            raise ValueError(f"{name} intersects a structure or a wet bank in {i}")
        tiles.append((i, mesh, size, hit))
        pieces.append(mesh[hit])
        owners.append(np.full(hit.sum(), i))

    # Node all the source edges together, including the 128 m tile seams.
    # A cut made independently on each side risks unmatched kerb vertices.
    old = np.concatenate(pieces)
    xz = local(old["p"][:, :, ::2])
    faces = sh.polygons(xz)
    lines = sh.union_all([plan.edges, *sh.boundary(faces)])
    parts = sh.get_parts(sh.polygonize(sh.get_parts(lines)))
    triangles = sh.get_parts(sh.constrained_delaunay_triangles(parts))
    st = sh.get_coordinates(triangles).reshape(-1, 4, 2)[:, :3]
    face, base = sh.STRtree(faces).query(sh.points(st.mean(1)), predicate="within")
    st = st[face]
    target = np.concatenate(owners)[base]
    abc = planes(xz, old["p"][:, :, 1].astype(float))[base]
    height = (st * abc[:, None, :2]).sum(2) + abc[:, 2:3]
    unique, first, inv = np.unique(st.reshape(-1, 2), axis=0, return_index=True, return_inverse=True)
    y = plan.profile(unique, height.ravel()[first])
    result = old[base].copy()
    result["p"][:, :, ::2] = world(unique)[inv.ravel()].reshape(st.shape)
    result["p"][:, :, 1] = y[inv.ravel()].reshape(height.shape)
    if len(materials) > 1:
        # A previous district may already have local metric paving UVs.
        # Subdivide them on the same planes as the matching heights.
        for axis in (0, 1):
            uv = planes(xz, old["uv"][:, :, axis].astype(float))[base]
            result["uv"][:, :, axis] = (st * uv[:, None, :2]).sum(2) + uv[:, 2:3]
    plan.label(st, result)
    # Determine winding and normals on the packed, not the survey, points.
    a, b, c = np.moveaxis(result["p"].astype(float), 1, 0)
    n = np.cross(b - a, c - a)
    flip = n[:, 1] < 0
    n[flip] *= -1
    result[flip] = result[flip, ::-1]
    result["n"] = np.rint(127 * n / np.maximum(np.linalg.norm(n, axis=1)[:, None], 1.e-9))[:, None]
    valid = n[:, 1] > 1.e-9
    # A height mismatch on a seam has no planimetric area. Compare every
    # exposed packed edge, not just the areas of the eight source tiles.
    if not np.array_equal(boundary(old), boundary(result[valid])):
        raise ValueError(f"Open joint or altered perimeter at {name}")
    blocks = []
    for i, old, size, hit in tiles:
        new = np.concatenate([old[~hit], result[valid & (target == i)]])
        change = abs(area(new) - area(old))
        if change > .001 or len(new) > 50000:
            raise ValueError(f"{name} tile {i}: area changed by {change:.6f} m², {len(new)} faces")
        patch.replace(i, len(old), size, 0, 0, new)
        blocks.append(new)
    print(f"{name}: {len(tiles)} tiles, {len(xz)} to {valid.sum()} street triangles.")
    return blocks

