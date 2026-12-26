"""Street finishes from the Les Halles market to the Grands Boulevards.

Distances follow the OSM ways in paris_montorgueil_survey. Elevations stay
on the packed terrain. A single cut includes all the side streets and curbs.
"""
import json

import numpy as np
import shapely as sh
from paris_guichets_sol import recut
from paris_halles import ROOT
from paris_hallespie import Ground, strip
from paris_maraisrues import CHANNEL, CURB, GRANITE, SLAB, band, frame
from paris_maraisrues import Plan as StreetPlan
from paris_montorgueil_survey import DATA, ROUTES
from shapely.ops import substring

MARCHE, PETITS, MONTMARTRE, BACHAUMONT, NORD, REX = ROUTES
BASALT = (36, (86, 82, 81), 0)
PORPHYRY = (36, (126, 117, 111), 6)
MOSAIC = (36, (155, 148, 139), 6)


class Plan(StreetPlan):
    def __init__(self, lanes=()):
        records = json.loads(DATA.read_text())
        self.axes = {name: sh.LineString(row["axis"]) for name, row in records.items()}
        self.samples, self.regions = [], []
        self.sections = {}
        for key, row in records.items():
            self.sections[key] = np.asarray(row["sections"], float)
            for s, h, count, *_ in row["sections"]:
                if count >= 8:
                    self.samples.append((*self.axes[key].interpolate(s).coords[0], h))

        # Lanes have been trimmed at vehicle crossings. Lay them first, so
        # the longitudinal gutters on the six main streets continue through.
        for line in lanes:
            if line.bounds[1] > -680:  # Existing paving south of Turbigo.
                continue
            self.coat(MARCHE, strip(line, 3.), GRANITE, 1.26,
                      custom=frame(line, line.length * .5))

        # Asphalt is retained between the kerbs. Break both sidewalks at
        # each intersecting street, including the oblique junction at Réaumur.
        self.walks(MONTMARTRE, [(16, 110), (118, 182)], 3.15, 8.2)
        self.walks(MONTMARTRE, [(499, 536), (544, 570), (595, 650), (659, 693),
                                (702, 765), (773, 784), (793, 807), (829, 890),
                                (899, 949)], 4.65, 9.8)
        self.walks(NORD, [(12, 56)], 2.85, 6.)
        self.walks(REX, [(6, 35), (45, 77), (87, 178)], 2.7, 6.1)

        self.street(BACHAUMONT, 3., 188., 6.5, 2.25, PORPHYRY)
        self.street(MONTMARTRE, 201.3, 411.2, 7.65, 3.05, GRANITE)
        self.street(MONTMARTRE, 411.2, 475., 7.65, 3.05, SLAB)
        self.street(NORD, 67., 121., 5., 1.95, PORPHYRY)
        self.street(REX, 189., 240., 5.95, 2.06, SLAB)

        # Fine pale mosaic aprons, dark stone curbs, small grey paving
        # blocks and transverse stone bands on the market corridor.
        for key, start, end in [(MARCHE, 9., 121.7), (MARCHE, 138., 345.76),
                                (PETITS, 0., 96.16)]:
            line = substring(self.axes[key], start, end)
            width = self.width(key, start, end, 3.65, 6.45)
            self.coat(key, band(line, -width[0], width[1]), MOSAIC, 1.84)
            self.coat(key, strip(line, 2.31), BASALT)
            self.coat(key, strip(line, 2.02), CHANNEL, 1.46)
            self.coat(key, strip(line, 1.90), GRANITE, 1.69)
            for s in np.arange(start + 14., end - 3., 25.):
                self.coat(key, strip(substring(self.axes[key], s - .11, s + .11), 2.01),
                          (36, (173, 168, 159), 6), 1.56)
        self.extent = sh.union_all([g for g, *_ in self.regions])
        # Node the finish outlines on the same centimetre grid as coat().
        # Near-coincident ends otherwise split when packed to float32. Never
        # round the original terrain vertices or its 128 m tile seams.
        self.edges = sh.union_all([g.boundary for g, *_ in self.regions], grid_size=.01)
        for shape, *_ in self.regions:
            sh.prepare(shape)

    def width(self, key, start, end, lo, hi):
        # Robust clearance to roof returns on both sides. A gap at an
        # intersection is not evidence that the sidewalk suddenly widens.
        rows = self.sections[key]
        local = rows[(rows[:, 0] >= start - 12) & (rows[:, 0] <= end + 12), 3:5]
        return np.clip(np.nanmedian(local, axis=0) + .43, lo, hi)

    def walks(self, key, sections, half, limit):
        for start, end in sections:
            line = substring(self.axes[key], start, end)
            a, b = self.width(key, start, end, half + 1.65, limit)
            for side, w in [(-1, a), (1, b)]:
                self.coat(key, band(line, *sorted((side * half, side * w))), SLAB, 1.23)
                self.coat(key, band(line, *sorted((side * half, side * (half + .22)))), CURB)

    def street(self, key, start, end, limit, half, material):
        line = substring(self.axes[key], start, end)
        a, b = self.width(key, start, end, half + 1.55, limit)
        self.coat(key, band(line, -a, b), SLAB, 1.26)
        self.coat(key, strip(line, half + .27), CURB)
        self.coat(key, strip(line, half + .12), CHANNEL)
        self.coat(key, strip(line, half), material, 1.23)

    def label(self, points, mesh):
        # Retain bespoke finishes and markings from preceding overlays.
        active = (mesh["id"][:, 0] == 5) & (mesh["tag"][:, 0] == 0)
        subset = mesh[active]
        super().label(points[active], subset)
        mesh[active] = subset


def pave(patch, lanes=()):
    plan = Plan(lanes)
    blocks = recut(ROOT, patch, plan, np.asarray, np.asarray, "Montorgueil", (5, 36, 41))
    ground = Ground(blocks)
    delta = np.abs([ground(x, z) - h for x, z, h in plan.samples])
    print(f"{len(delta)} IGN stations: median {np.median(delta):.3f}, max {delta.max():.3f} m")
    if len(delta) != 160 or np.median(delta) > .05 or delta.max() > .20:
        raise ValueError("Unexpected grade between Les Halles and the Grands Boulevards")
    return ground
