"""Interprétations sur murs existants du 5e. Empreintes OSM et blocs de la carte locale."""

import json
from pathlib import Path

import numpy as np
import shapely as sh
from paris_auxerrois import glass
from paris_eustache import arch
from paris_halles import ROOT, nearby
from paris_halles_mesh import (
    CLOSE,
    GLASS,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    WARM,
    Mesh,
    plane,
)
from paris_montorgueil_marche import _letters
from paris_nefs import pointed
from paris_ordres import panel_door

# OSM way, allowed source blocks, threshold, centre of the entrance bay.
SITES = {
    "cluny": ("41874779", (15320, 15372), 9.0, (3947, 710)),
    "severin": ("19740659", (17162, 17189), 8.5, (4066, 555)),
    "nicolas": ("43877261", (17251, 17252), 7.1, (4406, 898)),
    "medard": ("24406636", (15515, 15516), 9.5, (4396, 1932)),
    "julien": ("19741083", (17189,), 8.65, (4183, 566)),
    "hautpas": ("60279510", (15275, 17083, 17109), 29.0, (3773, 1511)),
    "bibliotheque": ("55353486", (15375, 15427), 30.4, (4093, 1132)),
}


def library(g, f, w, base, top, front):
    count = 19 if front else max(1, round(w / 4.55))
    step = w / count
    r = min(step * 0.35, 1.56)
    for y in (base + 6.6, base + 8.15):
        g.beam(f(0, y, 0.10), f(w, y, 0.10), 0.28, LIME, MID, 0.16)
    for i in range(count):
        c = (i + 0.5) * step
        if front and i == count // 2:
            panel_door(g, f, c, base - 0.24, base + 4.12, r)
        else:
            arch(
                g,
                f,
                c,
                base + 1.32,
                base + 4.08,
                0.72 * r,
                GLASS,
                divisions=2,
                tracery=False,
            )
        arch(g, f, c, base + 8.54, top - r - 0.82, r, GLASS, divisions=3, tracery=False)
    if front:
        letters = Mesh(np.asarray)
        _letters(
            letters,
            "BIBLIOTHEQUE SAINTE GENEVIEVE",
            0.087,
            0,
            base + 7.37,
            24,
            0.142,
            CLOSE,
            IRON,
        )
        for pts, *mat in letters.batches[CLOSE]:
            g.tri(
                *(f(w / 2 - v, y, d) for d, v, y in pts),
                mat=(mat[0], mat[1]),
                reach=CLOSE,
            )


def elevation(g, name, poly, ends, lo, hi):
    _, _, base, door = SITES[name]
    a, b = ends
    mid = (a + b) * 0.5
    n = (b - a)[::-1] * [-1, 1] / np.linalg.norm(b - a)
    # Orient by the exterior footprint, independently of the source winding.
    if poly.distance(sh.Point(mid + n * 2.2)) < poly.distance(sh.Point(mid - n * 2.2)):
        a, b = b, a
    f, w = plane(a, b)
    front = np.linalg.norm(mid - door) < 0.82 and lo < base + 1
    if name == "cluny" and mid[0] < 3926:
        base = 6.4
    bottom = max(lo + 0.21, base)
    top = hi - 0.45
    h = top - bottom
    if h < 3.6:
        return
    g.beam(f(0.1, top, 0.09), f(w - 0.1, top, 0.09), 0.34, LIME, MID, 0.24)
    if name == "bibliotheque" and h > 12:
        library(g, f, w, bottom, top, front)
        return
    gothic = name in ("severin", "medard")
    tower = h > 20
    count = max(1, round(w / (4.55 if name == "cluny" else 5.3)))
    if front and count % 2 == 0:
        count = max(1, count - 1)
    step = w / count
    for i in range(count):
        c = step * (i + 0.5)
        r = min(1.47, step * 0.265, h * 0.17)
        head = top - 0.78
        sill = bottom + min(2.1, h * 0.27)
        if tower:
            sill = top - 8.6
            for y in (sill - 0.45, bottom + h * 0.39):
                g.beam(f(0, y, 0.12), f(w, y, 0.12), 0.34, STONE, MID, 0.22)
        if front and i == count // 2:
            spring = bottom + min(3.21, h * 0.45)
            if gothic:
                pointed(g, f, c, bottom - 0.28, spring, r, 3)
            else:
                panel_door(g, f, c, bottom - 0.28, spring, r)
            sill = spring + r * 1.6 + 1
        if head - sill < 2.1:
            continue
        r = min(r, (head - sill) * 0.42)
        if gothic:
            glass(g, f, c, sill, head, 2 * r, 3 if r > 1 else 2)
        elif name == "cluny" and mid[0] >= 3926:
            # Croisées de l'hôtel, distinctes des baies maçonnées des thermes.
            for y in np.arange(sill, head - 1.6, 3.54):
                z = min(y + 2.42, head)
                g.quad(
                    f(c - 0.72, y, 0.06),
                    f(c + 0.72, y, 0.06),
                    f(c + 0.72, z, 0.06),
                    f(c - 0.72, z, 0.06),
                    GLASS,
                )
                for x in (c - 0.74, c, c + 0.74):
                    g.beam(f(x, y, 0.115), f(x, z, 0.115), 0.102, LIME, MID)
                for v in (y, z - 0.86, z):
                    g.beam(f(c - 0.81, v, 0.13), f(c + 0.81, v, 0.13), 0.139, LIME, MID)
        else:
            arch(
                g,
                f,
                c,
                sill,
                head - r,
                r,
                SHADE if name == "cluny" else GLASS,
                divisions=2,
                tracery=name not in ("cluny", "julien"),
            )
        if i and gothic:
            u = i * step
            g.beam(
                f(u, bottom - 0.15, 0.19), f(u, top - 1, 0.19), 0.54, STONE, MID, 0.46
            )


def monuments(patch):
    outlines = json.loads(
        Path(__file__).with_name("paris_cinq98_monuments.json").read_text()
    )
    seen = set()
    for i, layer, detail, size, _, m in nearby(
        ROOT, (3680, 480, 4510, 1960), include_relief=False
    ):
        sites = [k for k, (_, blocks, _, _) in SITES.items() if i in blocks]
        if not sites:
            continue
        old = patch.building(i) if i in patch.structures else m
        new = old.copy()
        for name in sites:
            poly = sh.Polygon(outlines[SITES[name][0]])
            coords = old["p"][:, :, ::2].astype(float)
            sel = (
                (new["id"][:, 0] == 15)
                & sh.contains_xy(poly.buffer(1.35), *coords.mean(1).T)
                & sh.contains_xy(
                    poly.buffer(2.1), coords[:, :, 0], coords[:, :, 1]
                ).all(1)
            )
            faces = {}
            for j in np.flatnonzero(sel):
                ends = np.unique(coords[j], axis=0)
                if len(ends) != 2:
                    continue
                a, b = ends
                length = np.linalg.norm(b - a)
                if length < 0.01:
                    continue
                p = new[j]
                col = (
                    WARM
                    if name == "cluny" and a[0] < 3926
                    else LIME
                    if name == "bibliotheque"
                    else STONE
                )
                p["id"] = col[0]
                p["rgb"] = col[1]
                p["tag"] = 0
                p["uv"][:, 0] = (coords[j] - a) @ ((b - a) / length)
                p["uv"][:, 1] = p["p"][:, 1] - SITES[name][2]
                if length >= 3.65:
                    faces.setdefault(tuple(ends.ravel()), []).extend(p["p"])
            g = Mesh(np.asarray)
            for key, points in faces.items():
                ends = np.array(key).reshape(2, 2)
                p = np.asarray(points)
                lo = min(p[:, 1])
                hi = min(max(p[(p[:, ::2] == end).all(1), 1]) for end in ends)
                ident = (name, key, float(lo), float(hi))
                if ident in seen:
                    continue
                seen.add(ident)
                elevation(g, name, poly, ends, lo, hi)
            print(name, i, sel.sum(), len(faces))
            patch.add(g)
        if i in patch.structures:
            patch.rebuild_structure(i, new)
        else:
            patch.replace(i, len(m), size, layer, detail, new)
    if {t[0] for t in seen} != set(SITES):
        raise ValueError("Missing monument")
