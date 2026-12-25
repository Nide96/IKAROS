"""Pedestrian precinct from Les Halles to Châtelet. Build after navarre.ikh.

The reference axes and LiDAR sections in paris_hallespie.json are in map
metres. See docs/v79/hallespie.md for provenance and authoring tolerances.
"""
import argparse
import json
import re
from pathlib import Path

import numpy as np
import shapely as sh

from paris_champs_sol import planes
from paris_guichets_sol import recut
from paris_halles import Overlay, ROOT
from paris_halles_mesh import Mesh, STONE, IRON, WOOD, CLOSE, TRIM


def strip(line, width):
    return line.buffer(width, cap_style="flat", join_style="mitre", mitre_limit=1.5)


class Streets:
    def __init__(self):
        records = json.loads(Path(__file__).with_suffix(".json").read_text())
        self.axes = {key: sh.LineString(row["axis"]) for key, row in records.items()}
        self.samples = []
        self.widths = {}
        for key, row in records.items():
            # Return 6 (building) lower envelope either side of the axis.
            # Median over sections rejects intersections and gaps in the roof.
            sample = np.array(row["sections"], dtype=float)
            self.widths[key] = np.nanmedian(sample[:, 3:5], axis=0)
            for s, h, count, *_ in sample:
                if count >= 8:
                    self.samples.append((*self.axes[key].interpolate(s).coords[0], h))
        self.regions = []

        def coat(name, shape, colour, tag=0, scale=1.):
            a = self.axes[name]
            centre = np.asarray(a.interpolate(.5, normalized=True).coords[0])
            u, v = np.subtract(a.coords[-1], a.coords[0])
            basis = np.array([[u, -v], [v, u]]) * scale / np.hypot(u, v)
            self.regions.append((sh.set_precision(shape, .005), centre, basis, colour, tag))

        # Rue Pierre-Lescot, smaller dark setts by the bike racks.
        lescot = self.axes["Lescot"]
        width = min(self.widths["Lescot"].min(), 9.0)
        coat("Lescot", strip(lescot, width), (129, 117, 106), 6, 1.18)
        # Keep the existing paving under the Canopée by stopping the band
        # on the surface street side of the west shopfronts.
        for side in (-1, 1):
            coat("Lescot", strip(lescot.offset_curve(side * 3.65), .14), (168, 155, 140))

        # Sainte-Opportune. Continue the narrow access road and its stone
        # verges past the triangular square, not through the station exit.
        access = sh.LineString([(4175, -280.9), (4186.57, -262.60), (4196.1, -245.7)])
        square = sh.Polygon([(4174, -279), (4205, -280), (4202, -241), (4188, -251)])
        opportune = self.axes["Opportune"]
        coat("Opportune", square | strip(opportune, 5.2), (157, 145, 131), 0, 1.55)
        coat("Opportune", strip(access, 2.45), (183, 170, 150))
        coat("Opportune", strip(access, 2.19), (100, 91, 83), 6)

        # Alternate bands and shallow stone joints visible by rue des Innocents.
        ferro = self.axes["Ferronnerie"]
        border = sh.Polygon(records["Ferronnerie"]["border"])
        apron = border | strip(ferro, self.widths["Ferronnerie"].min())
        coat("Ferronnerie", apron, (139, 120, 106), 6, 1.32)
        coat("Ferronnerie", strip(ferro, .18), (184, 164, 143))
        for s in (23., 54., 90., 111.):
            x, z = ferro.interpolate(s).coords[0]
            a = np.array([x, z])
            tangent = a - ferro.interpolate(s - 1).coords[0]
            across = tangent[::-1] * [-1, 1]
            for side in (-1, 1):
                line = sh.LineString([a, a + 15. * across * side + 5. * tangent])
                coat("Ferronnerie", strip(line, .14) & apron, (177, 154, 131))

        # Saint-Denis. Narrow shop entries and terraces bound the route.
        denis = self.axes["Denis"]
        width = self.widths["Denis"].min() + .55
        coat("Denis", strip(denis, width), (141, 132, 122), 0, 1.68)
        for side in (-1, 1):
            coat("Denis", strip(denis.offset_curve(side * 2.05), .115), (109, 102, 95), 6)

        # One central service strip and two broad paved aprons as observed
        # in May 2025. Terminate before the cross streets at both ends.
        # Clip against the two transverse kerbs rather than introducing a
        # square lip where this diagonal street meets quai de la Mégisserie.
        west = self.axes["Parvis"]
        quay = sh.LineString([(4156., -25.28), (4224., 2.41)])
        victoria = sh.LineString([(4160., -98.87), (4224., -73.18)])
        limits = strip(quay, 7.25) | strip(victoria, 6.40)
        apron = strip(west, 9.15) - limits
        # Short flares toward the end of the remaining service strip.
        mouth = sh.Polygon([(4178.90, -22.45), (4179.55, -23.64),
                            (4179.67, -25.31), (4183.61, -25.31),
                            (4184.43, -22.27), (4185.37, -20.58),
                            (4188.10, -18.62), (4184.11, -16.98), (4177.13, -20.66)])
        inner = strip(west, 2.20) | mouth
        coat("Parvis", apron, (154, 140, 123), 0, 1.2)
        coat("Parvis", apron & inner.buffer(.16, quad_segs=2), (196, 184, 169))
        coat("Parvis", apron & inner, (77, 74, 70), 6)
        self.extent = sh.union_all([g for g, *_ in self.regions])
        self.edges = sh.union_all([g.boundary for g, *_ in self.regions])
        for shape, *_ in self.regions:
            sh.prepare(shape)

    @staticmethod
    def profile(_, height):
        return height  # existing flight surface also carries actors and gallery entrances

    def label(self, points, mesh):
        x, z = points.mean(axis=1).T
        for shape, centre, basis, colour, tag in self.regions:
            active = sh.contains_xy(shape, x, z)
            mesh["id"][active] = 36
            mesh["tag"][active] = tag
            mesh["rgb"][active] = colour
            mesh["uv"][active] = (points[active] - centre) @ basis


class Ground:
    def __init__(self, blocks):
        m = np.concatenate(blocks)
        points = m["p"][:, :, ::2].astype(float)
        self.tree = sh.STRtree(sh.polygons(points))
        self.plane = planes(points, m["p"][:, :, 1].astype(float))

    def __call__(self, x, z):
        hits = self.tree.query(sh.Point(x, z), predicate="intersects")
        if not len(hits):
            raise ValueError(f"No street surface at {x}, {z}")
        return self.plane[hits[0]] @ [x, z, 1.]



def furniture(plan, ground, patch):
    """Align the narrow furniture strips with each street, not the tile grid."""
    pale = (21, (217, 211, 195))
    teak = (0, (178, 129, 83))
    enamel = (0, (215, 203, 165))
    canopy = (0, (140, 43, 36))

    def pose(s, v):
        a = np.array(axis.interpolate(s).coords[0])
        u = a - axis.interpolate(s - 1).coords[0]
        u /= np.linalg.norm(u)
        frame = np.array([u, u[::-1] * (-1, 1)])
        c = a + v * frame[1]
        return c, frame, ground(*c)

    def bench(s, side):
        # The white stone separators have two short feet, not closed blocks.
        c, frame, y = pose(s, side * 3.40)
        g = Mesh(lambda p: c + p @ frame)
        for t in (-.70, .70):
            g.box(t - .15, -.23, t + .15, .23, y - .06, y + .24, pale)
        g.box(-.87, -.25, .87, .25, y + .24, y + .46, pale, bottom=True)
        return g

    def planter(g, a, b, y):
        g.box(a-.59, b-.27, a+.59, b+.27, y-.055, y+.55, IRON)
        g.box(a-.62, b-.30, a+.62, b+.30, y+.55, y+.62, WOOD)
        g.box(a-.57, b-.25, a+.57, b+.25, y+.62, y+.63, (0, (68, 51, 35)))
        for j in range(3):
            x = a + .37 * (j - 1)
            for i in range(7):
                angle = 2.4 * (i + j*.65)
                h = .95 + .17 * np.cos(angle * 2.)
                t = np.array([np.cos(angle), np.sin(angle)]) * .32
                n = t[::-1] * [-.23, .23]
                leaf = (0, [(79, 123, 49), (67, 109, 46), (108, 132, 71)][i % 3])
                g.quad((x, b, y+.63), (x+n[0]+t[0]*.45, b+n[1]+t[1]*.45, y+.86),
                       (x+t[0], b+t[1], y+h), (x-n[0]+t[0]*.45, b-n[1]+t[1]*.45, y+.86),
                       leaf, CLOSE)

    def cafe(s, v):
        c, frame, y = pose(s, v)
        g = Mesh(lambda p: c + p @ frame)
        for x in (-2.85, 2.85):
            planter(g, x, 0., ground(*(c + x * frame[0])))
        for x in (-1.55, .0, 1.55):
            h = ground(*(c + x * frame[0]))
            g.post((x, 0), .055, h-.04, h+.70, IRON, CLOSE, 6)
            g.post((x, 0), .30, h+.70, h+.75, enamel, CLOSE, 10)
            for side in (-1, 1):
                u = x + side * .56
                g.box(u-.17, -.18, u+.17, .18, h+.405, h+.45, teak, CLOSE)
                for t in (-.14, .14):
                    for z in (-.15, .15):
                        g.box(u+t-.018, z-.018, u+t+.018, z+.018, h-.04,
                              h + (.82 if t * side > 0 else .405), WOOD, TRIM)
                g.box(u+side*.14-.021, -.15, u+side*.14+.021, .15, h+.68, h+.82, teak, CLOSE)
        # Separate canvas and frame. No decals above the footpath.
        for x in (-1.75, 1.75):
            g.post((x, .72), .036, y-.095, y+2.32, IRON, CLOSE, 6)
            g.beam((x, .72, y+2.32), (x, -.76, y+2.18), .043, IRON, CLOSE)
        for j in range(15):
            x = -2.40 + j * .32
            cloth = canopy if j % 2 == 0 else enamel
            g.quad((x,-.78,y+2.2), (x,.78,y+2.35), (x+.32,.78,y+2.35),
                   (x+.32,-.78,y+2.2), cloth, CLOSE)
            g.wall((x,-.78), (x+.32,-.78), y+2.04, y+2.2, cloth, CLOSE)
        return g

    for key, axis in plan.axes.items():
        group = Mesh(np.asarray)
        objects = []
        if key == "Parvis":
            for j, s in enumerate((12., 20., 28., 36., 44., 51., 59.)):
                for side in (-1, 1):
                    if (side, j) in [(1, 1), (-1, 4)]:
                        c, frame, y = pose(s, side * 3.43)
                        g = Mesh(lambda p, c=c, f=frame: c + p @ f)
                        planter(g, 0., 0., y)
                        objects.append(g)
                    else:
                        objects.append(bench(s, side))
        if key == "Ferronnerie":
            objects.extend([cafe(15., 5.45), cafe(56., 4.55)])
        if key == "Denis":
            objects.extend([cafe(29., -4.25), cafe(98., -4.25)])
        if key == "Lescot":
            # Low steel bicycle stands arranged beside the shopfronts.
            for s in (54., 88., 137.):
                c, frame, _ = pose(s, 4.4)
                g = Mesh(lambda p, c=c, f=frame: c + p @ f)
                for x in (-1.5, -.5, .5, 1.5):
                    h = ground(*(c + x * frame[0]))
                    g.strips([(x,-.40,h-.05), (x,-.40,h+.70), (x,-.31,h+.79),
                              (x,.31,h+.79), (x,.40,h+.70), (x,.40,h-.05)], .044, IRON, CLOSE)
                objects.append(g)
        if key == "Opportune":
            for s in (10., 14., 18., 22.):
                c, frame, y = pose(s, 3.85)
                g = Mesh(lambda p, c=c, f=frame: c + p @ f)
                g.box(-.24, -.24, .24, .24, y-.05, y+.48, STONE)
                objects.append(g)
        # One spatial batch per street and detail level.
        for obj in objects:
            for reach, faces in obj.batches.items():
                for points, *data in faces:
                    p = np.asarray(points, dtype=float)
                    p[:, :2] = obj.to_world(p[:, :2])
                    group.batches[reach].append((p, *data))
        patch.add(group)


def reconstruct(source, out):
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(r'"([\w-]+\.ikh)"', spec.split("districtFiles", 1)[1].split("};", 1)[0])
    patch = Overlay(source, order[:order.index("navarre.ikh") + 1])
    plan = Streets()
    blocks = recut(source, patch, plan, np.asarray, np.asarray, "Halles", (5, 36))
    ground = Ground(blocks)
    delta = np.abs([ground(x, z) - h for x, z, h in plan.samples])
    print(f"{len(delta)} LiDAR sections: median {np.median(delta):.3f}, max {delta.max():.3f} m")
    if len(delta) != 42 or np.median(delta) > .07 or delta.max() > .22:
        raise ValueError("Unexpected local grade")
    out.mkdir(parents=True, exist_ok=True)
    furniture(plan, ground, patch)
    patch.save(out / "hallespie.ikh")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path, default=ROOT)
    args = cli.parse_args()
    reconstruct(args.source, args.out)
