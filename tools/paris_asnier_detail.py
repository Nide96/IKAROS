"""Small-scale joinery, zinc and limestone in local façade coordinates."""

from math import cos, sin, tau

import numpy as np
from paris_eustache import arc
from paris_halles_mesh import (
    CLOSE,
    FAR,
    IRON,
    LIME,
    MID,
    SHADE,
    STONE,
    TRIM,
    WARM,
    plane,
)
from paris_paroisses import CHALK, course
from paris_quais import band
from paris_sens_detail import CHISEL, GLASS, LIGHT, REVEAL, SHINGLE, shifted

SASH = (0, (220, 215, 201))
VELUX = (34, (74, 84, 93), 5)
ZINC = (4, (115, 121, 129))
PIPE = (43, (79, 76, 71))
SOOT = (0, (78, 64, 54))
TERRA = (0, (145, 81, 61))


def frame(a, b):
    f, w = plane(a, b)
    return shifted(f, w / 2, 0), w / 2


def block(g, f, a, b, back, out, y, t, mat, reach=FAR, under=False):
    loop = [f(x, 0, z)[:2] for x, z in [(a, back), (b, back), (b, out), (a, out)]]
    g.solid(loop, y, t, mat, reach, bottom=under)


def panel(g, f, x, b, t, w, mat, depth, lip=0.043, reach=CLOSE):
    for u in (x - w, x + w):
        band(g, f, u - lip, u + lip, b - lip, t + lip, mat, depth, reach)
    for y in (b, t):
        band(g, f, x - w + lip, x + w - lip, y - lip, y + lip, mat, depth, reach)


def light(
    g, f, x, b, t, w, rows=7, cols=4, transom=0.73, trim=LIGHT, shade=GLASS, stone=True
):
    """Reflected sash, fine glazing bars, external drip and raised jamb."""
    a, c = x - w, x + w
    band(g, f, a - 0.081, c + 0.081, b - 0.061, t + 0.083, SHADE, 0.022, FAR)
    band(g, f, a - 0.028, c + 0.028, b - 0.024, t + 0.032, REVEAL, 0.04, FAR)
    band(g, f, a, c, b, t, shade, 0.059, FAR)
    panel(g, f, x, b, t, w, SASH, 0.086, 0.038, MID)
    for i in range(1, cols):
        u = a + i * 2 * w / cols
        d = 0.029 if i * 2 == cols else 0.013
        band(g, f, u - d, u + d, b, t, SASH, 0.092, MID if d > 0.02 else CLOSE)
    for i in range(1, rows):
        y = b + (t - b) * i / rows
        band(g, f, a, c, y - 0.012, y + 0.012, SASH, 0.098, CLOSE)
    if transom:
        y = b + (t - b) * transom
        band(g, f, a, c, y - 0.053, y + 0.053, SASH, 0.111, MID)
    if stone:
        for i in (a - 0.109, c + 0.109):
            g.beam(
                f(i, b - 0.052, 0.075), f(i, t + 0.054, 0.075), 0.151, trim, MID, 0.165
            )
        course(g, f, a - 0.204, c + 0.204, t + 0.099, 0.155, 0.171, trim, MID)
        course(g, f, a - 0.185, c + 0.185, t + 0.218, 0.066, 0.204, trim, CLOSE)
    course(g, f, a - 0.167, c + 0.167, b - 0.086, 0.122, 0.254, trim, MID)
    band(g, f, a - 0.134, c + 0.134, b - 0.195, b - 0.14, CHISEL, 0.042, CLOSE)


def rail(g, f, x, b, w, high=0.473, out=0.322, scroll=False):
    for y in (b + 0.045, b + high):
        g.beam(f(x - w, y, out), f(x + w, y, out), 0.043, IRON, MID, 0.042, True)
        for u in (x - w, x + w):
            g.beam(f(u, y, 0.062), f(u, y, out), 0.037, IRON, CLOSE)
    for u in np.linspace(x - w, x + w, 2 * max(2, round(w * 5)) + 1):
        if scroll and abs(u - x) < 0.154:
            continue
        g.beam(f(u, b + 0.04, out), f(u, b + high, out), 0.024, IRON, CLOSE)
    if scroll:
        arc(
            g,
            f,
            x,
            b + high * 0.5 + 0.018,
            0.136,
            0.021,
            out + 0.008,
            IRON,
            CLOSE,
            12,
            True,
            high * 0.401,
        )


def eave(g, f, w, h, heavy=True):
    course(g, f, -w, w, h - 0.172, 0.19, 0.207, STONE, FAR)
    course(g, f, -w, w, h - 0.033, 0.143, 0.304, LIGHT, FAR)
    course(g, f, -w, w, h + 0.069, 0.065, 0.331, ZINC, MID)
    if heavy:
        for x in np.arange(-w + 0.18, w - 0.11, 0.35):
            g.beam(
                f(x, h - 0.272, 0.142),
                f(x, h - 0.127, 0.142),
                0.129,
                LIME,
                CLOSE,
                0.174,
            )
    for x in (-w + 0.117, w - 0.117):
        g.beam(f(x, h + 0.014, 0.21), f(x, 9.78, 0.21), 0.093, PIPE, MID)
        for y in np.arange(11, h, 2.38):
            course(g, shifted(f, x, 0.139), -0.075, 0.075, y, 0.033, 0.125, IRON, TRIM)


def flower(g, f, x, y, r, out, mat=LIGHT, reach=CLOSE):
    # Scallop relief on keystones, cymatium and dormers.
    for a in np.linspace(0, tau, 9)[:-1]:
        g.tri(
            f(x, y, out + 0.043),
            f(x + cos(a - 0.25) * r, y + sin(a - 0.25) * r, out),
            f(x + cos(a + 0.25) * r, y + sin(a + 0.25) * r, out),
            mat,
            reach,
        )
    arc(g, f, x, y, r * 0.281, r * 0.121, out + 0.05, mat, reach, 8, True)


def dormer(g, f, x, y, r=0.63, h=1.6, kind="round", depth=2.58, cap=0.43):
    p = shifted(f, x, -0.147)
    a = y + 0.11
    t = a + h
    body = CHALK if kind != "slate" else SHINGLE
    # Actual solid cheeks project in front of the incline. The apron and
    # cap run back to their intersections with the slates.
    if kind == "eye":
        cy = y + 0.88
        block(g, p, -r, r, -depth, -0.05, y - 0.04, cy, SHINGLE)
        for i in range(18):

            def pt(j, d=0):
                theta = tau * j / 18
                return p(cos(theta) * r, cy + sin(theta) * r, d)

            g.tri(p(0, cy), pt(i), pt(i + 1), VELUX if i % 2 else GLASS)
            if i < 9:
                g.quad(pt(i), pt(i + 1), pt(i + 1, -depth), pt(i, -depth), SHINGLE)
        arc(g, p, 0, cy, r * 0.64, 0.22, 0.11, body, FAR, 18, True)
        arc(g, p, 0, cy, r, 0.102, 0.164, LIGHT, MID, 12)
        for i in (-1, 0, 1):
            u = i * r * 0.31
            l = ((r * 0.676) ** 2 - u * u) ** 0.5
            band(g, p, u - 0.019, u + 0.019, cy - l, cy + l, SASH, 0.067, CLOSE)
        band(g, p, -r * 0.64, r * 0.64, cy - 0.024, cy + 0.024, SASH, 0.076, MID)
        return
    block(g, p, -r, r, -depth, 0, y - 0.06, t, body)
    light(
        g, p, 0, a + 0.095, t - 0.164, r * 0.687, rows=4, cols=3, transom=0, stone=False
    )
    if kind in ("slate", "cap"):
        top = p(0, t + cap, 0.132)
        back = p(0, t + cap, -depth)
        g.tri(p(-r, t), p(r, t), top, body)
        for s in (-1, 1):
            g.quad(
                p(s * (r + 0.09), t, 0.132),
                top,
                back,
                p(s * (r + 0.09), t, -depth),
                SHINGLE,
            )
            g.beam(
                p(s * (r + 0.085), t, 0.14),
                top,
                0.071,
                ZINC if kind == "slate" else LIGHT,
                MID,
            )
        if kind == "cap":
            flower(g, p, 0, t + 0.21, 0.13, 0.145, LIME)
            course(g, p, -r - 0.137, r + 0.137, t, 0.135, 0.252, LIME, MID)
    else:
        for u, v in zip(np.linspace(0, tau / 2, 13), np.linspace(0, tau / 2, 13)[1:]):

            def pt(angle, d):
                return p(r * cos(angle), t + cap * sin(angle), d)

            g.tri(p(0, t), pt(u, 0), pt(v, 0), body)
            g.quad(pt(u, 0), pt(v, 0), pt(v, -depth), pt(u, -depth), SHINGLE)
        arc(g, p, 0, t, r, 0.102, 0.188, STONE, FAR, 14, False, cap)
        arc(g, p, 0, t, r + 0.081, 0.064, 0.23, LIGHT, MID, 14, False, cap + 0.1)
        if kind == "round":
            flower(g, p, 0, t + 0.103, 0.227, 0.072, WARM)
        for s in (-1, 1):
            course(g, p, s * r - 0.197, s * r + 0.197, t, 0.125, 0.237, LIGHT, MID)


def stack(g, x, z, a, b, base, top, n=3):
    cap = top - 0.49
    g.box(x - a, z - b, x + a, z + b, base, cap, STONE)
    g.box(
        x - a - 0.06,
        z - b - 0.061,
        x + a + 0.06,
        z + b + 0.061,
        cap - 0.159,
        cap + 0.073,
        WARM,
    )
    g.box(
        x - a - 0.078,
        z - b - 0.076,
        x + a + 0.078,
        z + b + 0.076,
        cap + 0.055,
        cap + 0.121,
        SOOT,
        MID,
    )
    for j, d in enumerate(np.linspace(-0.71, 0.71, n)):
        xy = (x + d * a, z) if a > b else (x, z + d * b)
        h = top - 0.07 * (j % 2)
        g.post(xy, 0.116, cap + 0.062, h - 0.026, TERRA, MID, n=8)
        g.post(xy, 0.137, h - 0.074, h, SOOT, CLOSE, n=8)


def slate(g, chain, span, spacing=0.55):
    """Vertical panel joints interpolated on each roof plane."""
    a, b, c, d = [np.asarray(p) for p in chain]
    g.quad(a, b, c, d, SHINGLE)
    for f in np.linspace(0, 1, max(1, round(span / spacing)) + 1)[1:-1]:
        g.beam(a + (b - a) * f, d + (c - d) * f, 0.031, ZINC, CLOSE)
