"""Notre-Dame-de-Clignancourt. Local U follows the facade, V points to the square."""

import argparse
import re
from itertools import pairwise
from math import cos, pi, sin, tau
from pathlib import Path

import numpy as np
from paris_architecture import ROOT
from paris_est68.trees import GroundQuery
from paris_halles import Overlay, nearby
from paris_halles_mesh import (
    CLOSE,
    FAR,
    LIME,
    MID,
    SHADE,
    SLATE,
    STONE,
    WARM,
    ZINC,
    Mesh,
    sides,
)
from paris_industrial import lathe
from paris_onze_eglises.build import check, components
from paris_statues import bulb, frame, panel, robed
from paris_vingt_gambetta.build import verify

O = np.array([4061.42, -3961.28])
R = np.array([[0.928, 0.371], [-0.371, 0.928]]) / np.hypot(0.928, 0.371)


def world(v):
    return np.array(v) @ R + O


def local(v):
    return (v - O) @ R.T


GRAY = (21, (164, 152, 132))
BUFF = (21, (205, 185, 151))
CREAM = (21, (233, 218, 191))
MORTAR = (21, (169, 152, 125))
IRON = (43, (51, 55, 61))
GLASS = (34, (61, 72, 87), 4)
DARK = (0, (34, 38, 43))
BLACK = (0, (25, 26, 31))
LEAD = (43, (94, 101, 111))
OXIDE = (0, (98, 62, 47))
WOOD = (0, (65, 38, 35))
GILT = (0, (197, 150, 78))
FRONT = frame()


def band(g, p, x, z, y, r, t, mat, half=True, lod=MID, n=24):
    def v(i, r):
        a = i * (pi if half else tau) / n
        return p(x + r * cos(a), z, y + r * sin(a))

    for i in range(n):
        if t >= r:
            g.tri(p(x, z, y), v(i, r), v(i + 1, r), mat, lod)
        else:
            g.quad(v(i, r - t), v(i, r), v(i + 1, r), v(i + 1, r - t), mat, lod)


def arch(g, p, x, y, top, w, off=0.025, mat=GLASS, glass=True, lod=MID):
    r = w / 2
    panel(g, p, x - r, x + r, off, y, top, mat, lod)
    band(g, p, x, off, top, r, r, mat, lod=lod, n=14)
    band(g, p, x, off + 0.039, top, r + 0.122, 0.155, LIME, lod=lod, n=15)
    for i in (-1, 1):
        a = x + i * (r + 0.069)
        g.beam(
            p(a, off + 0.051, y - 0.024),
            p(a, off + 0.051, top + 0.018),
            0.134,
            LIME,
            lod,
        )
    g.beam(
        p(x - r - 0.17, off + 0.069, y),
        p(x + r + 0.17, off + 0.069, y),
        0.156,
        WARM,
        lod,
        ends=True,
    )
    if glass:
        for i in (-1, 0, 1):
            a = x + r * 0.502 * i
            g.beam(
                p(a, off + 0.044, y),
                p(a, off + 0.044, top + r * (0.951 - 0.104 * abs(i))),
                0.047,
                IRON,
                CLOSE,
            )
        for b in np.linspace(y + 0.338, top, 5):
            g.beam(
                p(x - r, off + 0.044, b), p(x + r, off + 0.044, b), 0.046, IRON, CLOSE
            )


def cross(g, u, v, h, r):
    g.beam((u, v, h), (u, v, h + r), 0.071 * r, IRON, 0, ends=True)
    g.beam(
        (u - r * 0.311, v, h + r * 0.691),
        (u + r * 0.311, v, h + r * 0.691),
        0.067 * r,
        IRON,
        0,
        ends=True,
    )
    bulb(g, FRONT, (u, v, h + 0.712 * r), (0.067 * r, 0.067 * r, 0.067 * r), GILT, MID)


def portal(g):
    # The recessed entrance is actually open to the double timber doors.
    for i in range(8):
        g.box(
            -9.86 - 0.078 * i,
            -1.7,
            9.86 + 0.078 * i,
            0.88 + 0.405 * i,
            30.23,
            31.826 - 0.159 * i,
            STONE,
        )
    g.box(-5.36, -5.43, 5.36, -3.34, 28.21, 40.5, STONE)
    y = 35.618
    r = 2.215
    for k in (-1, 1):
        a, b = sorted([k * r, k * 5.36])
        g.box(a, -3.42, b, 0.028, 28.54, 40.231, BUFF)
        for j in range(2):
            x = k * (4.947 + j * 0.235)
            g.box(x - 0.122, -0.18, x + 0.122, 0.178 + j * 0.084, 31.793, 46.896, STONE)
        for b0, b1, m in [
            (31.8, 32.4, SHADE),
            (32.4, 32.619, STONE),
            (32.619, 32.768, LIME),
        ]:
            g.box(a, -0.032, b, 0.227, b0, b1, m)
        for j in range(9):
            t = 32.92 + j * 0.328
            bulb(
                g,
                FRONT,
                (k * (r + 0.208), 0.208, t),
                (0.079, 0.067, 0.079),
                WARM,
                CLOSE,
            )
        for j in range(5):
            z = -2.954 + j * 0.657
            for l in range(6):
                h = 32.035 + l * 0.592
                g.wall(
                    (k * (r - 0.017), z - 0.203),
                    (k * (r - 0.017), z + 0.203),
                    h,
                    h + 0.403,
                    WARM,
                    CLOSE,
                )
                g.wall(
                    (k * (r - 0.026), z - 0.153),
                    (k * (r - 0.026), z + 0.153),
                    h + 0.052,
                    h + 0.35,
                    LIME,
                    CLOSE,
                )
        for x in (r + 0.047, r + 0.371):
            g.beam((k * x, 0.161, 31.994), (k * x, 0.161, y), 0.111, CREAM, MID)
        # Small door under a peaked archivolt.
        x = k * 7.837
        arch(g, FRONT, x, 31.81, 35.55, 2.218, -0.865, SHADE, False, FAR)
        for s in (-1, 1):
            g.beam(
                (x + s * 1.654, -0.719, 36.132), (x, -0.719, 37.665), 0.176, LIME, MID
            )
            g.beam(
                (x + s * 1.613, -0.719, 31.853),
                (x + s * 1.613, -0.719, 36.144),
                0.181,
                STONE,
                MID,
            )
        panel(g, FRONT, x - 1.071, x + 1.071, -0.83, 31.81, 35.456, WOOD, FAR)
        band(g, FRONT, x, -0.824, 35.50, 1.08, 1.08, STONE)
        g.beam((x - 1.316, -0.721, 35.55), (x + 1.316, -0.721, 35.55), 0.166, LIME, MID)
        for angle in range(7):
            t = angle * pi / 6
            g.beam(
                (x, -0.781, 35.55),
                (x + 0.917 * cos(t), -0.781, 35.55 + 0.917 * sin(t)),
                0.028,
                LIME,
                CLOSE,
            )
        for i in (-1, 1):
            for j in range(3):
                u = x + i * 0.532
                panel(
                    g,
                    FRONT,
                    u - 0.437,
                    u + 0.437,
                    -0.815,
                    32.036 + j * 1.117,
                    33.011 + j * 1.117,
                    OXIDE,
                    CLOSE,
                )
                panel(
                    g,
                    FRONT,
                    u - 0.344,
                    u + 0.344,
                    -0.798,
                    32.138 + j * 1.117,
                    32.882 + j * 1.117,
                    WOOD,
                    CLOSE,
                )
    # Barrel vault, archivolts and carved coffers, cut from the same radial profile.
    for i in range(36):

        def pt(i, v, r=r):
            a = i * pi / 36
            return r * cos(a), v, y + r * sin(a)

        g.quad(pt(i, -3.4), pt(i, 0.03), pt(i + 1, 0.03), pt(i + 1, -3.4), STONE)
        for v in (0.028,):
            a = pt(i, v)
            b = pt(i + 1, v)
            g.quad(a, b, (b[0], v, 40.231), (a[0], v, 40.231), BUFF)
        for t, w, m, v in [
            (r + 0.083, 0.131, CREAM, 0.156),
            (r + 0.371, 0.32, LIME, 0.129),
            (r + 0.466, 0.112, CREAM, 0.159),
        ]:
            g.quad(
                pt(i, v, t),
                pt(i, v, t - w),
                pt(i + 1, v, t - w),
                pt(i + 1, v, t),
                m,
                MID,
            )
        if i % 2:
            continue
        for j in range(5):
            v = -2.954 + j * 0.657
            for width, rad, m in [(0.687, r - 0.036, SHADE), (0.49, r - 0.051, LIME)]:
                w = width * 0.212
                g.quad(
                    pt(i + 1 - width, v - w, rad),
                    pt(i + 1 - width, v + w, rad),
                    pt(i + 1 + width, v + w, rad),
                    pt(i + 1 + width, v - w, rad),
                    m,
                    CLOSE,
                )
        bulb(
            g, FRONT, pt(i + 0.82, 0.212, r + 0.228), (0.077, 0.059, 0.077), WARM, CLOSE
        )
    g.box(-0.322, -0.52, 0.322, 0.369, 38.07, 38.534, STONE)
    g.box(-0.411, -0.5, 0.411, 0.438, 38.53, 38.667, LIME)
    robed(g, (0, 0.218, 38.63), 1.235, depth=0.884, reach=CLOSE)
    panel(g, FRONT, -1.421, 1.421, -3.31, 31.747, 35.855, WOOD, FAR)
    band(g, FRONT, 0, -3.293, 36, 1.565, 1.565, WARM)
    # Relief in the recessed lunette above the doors.
    for i in range(13):
        a = i * pi / 12
        g.beam(
            (0.562 * cos(a), -3.243, 36 + 0.562 * sin(a)),
            (1.37 * cos(a), -3.243, 36 + 1.37 * sin(a)),
            0.067,
            LIME,
            CLOSE,
        )
    bulb(g, FRONT, (0, -3.211, 36.399), (0.217, 0.116, 0.232), LIME, CLOSE, 12, 6)
    for k in (-1, 1):
        for j in range(6):
            g.beam(
                (k * 0.121, -3.195, 36.481),
                (k * (1.171 - j * 0.105), -3.181, 36.756 - 0.121 * j),
                0.137,
                CREAM,
                CLOSE,
            )
    g.box(-1.65, -3.374, 1.65, -3.121, 35.756, 36.02, LIME)
    for j in (-1, 1):
        for i in range(4):
            x = j * 0.689
            b = 31.97 + i * 0.911
            panel(g, FRONT, x - 0.612, x + 0.612, -3.283, b, b + 0.825, OXIDE, CLOSE)
            panel(
                g,
                FRONT,
                x - 0.525,
                x + 0.525,
                -3.265,
                b + 0.082,
                b + 0.745,
                WOOD,
                CLOSE,
            )
        bulb(g, FRONT, (j * 0.19, -3.156, 33.615), (0.079, 0.068, 0.123), GILT, CLOSE)


def facade(g):
    # Tall tripartite gallery with two transoms and a pair of oculi.
    p = FRONT
    band(g, p, 0, 0.135, 43.89, 2.536, 2.536, DARK, lod=0)
    panel(g, p, -2.536, 2.536, 0.135, 40.758, 43.89, DARK, FAR)
    for r, d, w, m in [
        (2.624, 0.20, 0.129, STONE),
        (2.817, 0.242, 0.195, LIME),
        (2.908, 0.28, 0.112, WARM),
    ]:
        band(g, p, 0, d, 43.89, r, w, m)
    # Round head of the central light, vertical tracery and small spandrels.
    arch(g, p, 0, 42.392, 45.297, 1.436, 0.161, GLASS, True)
    for j in (-1, 1):
        x = 1.716 * j
        for i in (-1, 0, 1):
            g.beam(
                (x + i * 0.304, 0.232, 42.39),
                (x + i * 0.304, 0.232, 44.411 - 0.082 * abs(i)),
                0.038,
                IRON,
                CLOSE,
            )
        for y in (42.983, 43.489, 43.994):
            g.beam((x - 0.646, 0.211, y), (x + 0.646, 0.211, y), 0.038, IRON, CLOSE)
        g.beam((0.838 * j, 0.286, 45.534), (1.142 * j, 0.287, 46.122), 0.101, LIME, MID)
    for i in range(-2, 3):
        x = 1.008 * i
        for y in (40.814, 41.636):
            panel(g, p, x - 0.434, x + 0.434, 0.148, y, y + 0.715, GLASS)
        g.beam((x - 0.492, 0.282, 40.656), (x - 0.492, 0.282, 42.391), 0.107, LIME, MID)
    for y in (40.706, 41.574, 42.381):
        g.beam((-2.66, 0.25, y), (2.66, 0.25, y), 0.129, LIME, MID)
    for k in (-1, 1):
        for x, y in [(0.832, 45.64), (2.515, 43.86)]:
            g.box(k * x - 0.114, 0.125, k * x + 0.114, 0.364, 40.695, y, CREAM)
        x = k * 1.709
        arch(g, p, x, 42.388, 43.87, 1.368, 0.169, GLASS, False)
        band(g, p, x, 0.198, 45.176, 0.372, 0.372, IRON, False)
        band(g, p, x, 0.238, 45.176, 0.512, 0.157, CREAM, False)
        # Carved stone figures, niche hoods and projecting consoles.
        x = k * 3.94
        arch(g, p, x, 42.15, 44.47, 1.115, 0.21, SHADE, False)
        for j in range(3):
            g.box(
                x - 0.451 - j * 0.063,
                0.112,
                x + 0.451 + j * 0.063,
                0.504 + 0.061 * j,
                41.766 + j * 0.131,
                41.897 + j * 0.131,
                LIME if j % 2 == 0 else STONE,
            )
        robed(
            g,
            (x, 0.405, 42.132),
            1.984,
            angle=0.141 * k,
            style="saint",
            lean=k,
            depth=0.813,
            reach=MID,
        )
        for j in range(4):
            u = k * (3.25 + j * 0.423)
            g.beam((u, 0.195, 45.629), (u, 0.29, 46.24), 0.135, LIME, CLOSE)
    for b, t, m, d in [
        (40.207, 40.39, WARM, 0.333),
        (40.39, 40.673, LIME, 0.45),
        (46.663, 46.807, STONE, 0.285),
        (46.806, 47.062, LIME, 0.54),
    ]:
        g.box(-5.465, -0.512, 5.465, d, b, t, m)
    # Clock in the tympanum.
    for r, d, m in [
        (1.029, 0.27, LIME),
        (0.913, 0.347, MORTAR),
        (0.825, 0.39, CREAM),
        (0.74, 0.414, IRON),
        (0.675, 0.432, LIME),
    ]:
        band(g, p, 0, d, 48.224, r, r, m, False, n=40, lod=0)
    for j in range(12):
        a = tau * j / 12
        g.beam(
            (0.507 * cos(a), 0.47, 48.224 + 0.507 * sin(a)),
            (0.642 * cos(a), 0.47, 48.224 + 0.642 * sin(a)),
            0.067,
            IRON,
            MID,
        )
    for x, y in [(-0.307, 0.224), (0.484, 0.286)]:
        g.beam((0, 0.478, 48.224), (x, 0.478, 48.224 + y), 0.068, BLACK, MID)
    for k in (-1, 1):
        g.beam(
            (k * 5.713, 0.278, 46.946), (0, 0.278, 50.143), 0.344, LIME, FAR, ends=True
        )
        g.beam((k * 5.568, 0.29, 46.717), (0, 0.29, 49.839), 0.106, WARM, MID)
        for j in range(15):
            x = k * (0.221 + j * 0.339)
            y = 49.739 - abs(x) * 0.556
            g.box(x - 0.077, 0.126, x + 0.077, 0.338, y - 0.191, y, LIME, CLOSE)
    g.box(-0.247, -0.305, 0.247, 0.322, 50.086, 50.38, WARM)
    cross(g, 0, 0.047, 50.36, 1.574)


def poly_apse(g, center, r, low, top, peak, n=10, windows=False, angle=0):
    u, v = center
    loop = [
        (u + r * cos(angle + tau * i / n), v + r * sin(angle + tau * i / n))
        for i in range(n)
    ]
    g.solid(loop, low, top, STONE)
    g.solid(
        [(u + (x - u) * 1.048, v + (z - v) * 1.048) for x, z in loop],
        top - 0.174,
        top + 0.121,
        LIME,
        MID,
    )
    for a, b in sides(loop):
        x, z = a
        g.tri((*a, top + 0.114), (*b, top + 0.114), (u, v, peak), ZINC)
        g.beam((x, z, top + 0.166), (u, v, peak + 0.04), 0.079, LEAD, MID)
        if windows:
            dx, dz = np.subtract(b, a)
            p = frame(np.arctan2(-dz, -dx), ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, 0))
            width = min(1.304, np.hypot(dx, dz) * 0.472)
            arch(g, p, 0, top - 5.06, top - 1.785, width)
            g.post((x, z), 0.221, low, top - 0.291, STONE, MID)
            g.post((x, z), 0.313, top - 5.306, top - 5.082, LIME, MID)
            g.beam((*a, top - 5.253), (*b, top - 5.253), 0.151, WARM, MID)


def nave(g):
    # Two sloping aisles, pitched nave, a semicircular chapel at either side.
    g.box(-5.347, -62.411, 5.347, -3.91, 27.23, 46.967, STONE)
    g.box(-5.347, -4.43, 5.347, 0.092, 40.196, 46.967, BUFF)
    for k in (-1, 1):
        a, b = sorted([k * 4.82, k * 10.437])
        g.box(a, -66.29, b, -0.898, 27.34, 39.541, STONE)
        g.box(a - 0.132, -66.324, b + 0.132, -0.733, 39.36, 39.609, LIME)
        g.box(a - 0.029, -66.295, b + 0.029, -0.917, 31.492, 32.217, WARM)
        g.box(a - 0.129, -66.32, b + 0.129, -0.913, 32.217, 32.408, LIME)
        g.quad(
            (k * 5.25, -0.621, 41.288),
            (k * 10.748, -0.621, 39.574),
            (k * 10.748, -66.351, 39.574),
            (k * 5.25, -66.351, 41.288),
            ZINC,
        )
        g.tri(
            (k * 5.29, -0.793, 39.502),
            (k * 10.66, -0.793, 39.502),
            (k * 5.29, -0.793, 41.274),
            BUFF,
        )
        g.beam((k * 5.25, -0.583, 41.301), (k * 10.706, -0.583, 39.571), 0.194, LIME, 0)
        g.beam((k * 10.63, -0.616, 39.531), (k * 10.63, -66.28, 39.531), 0.137, LEAD)
        for z in np.arange(-46.55, 0, 1.375):
            g.beam((k * 5.276, z, 41.316), (k * 10.717, z, 39.622), 0.058, LEAD, CLOSE)
        for z in np.arange(-46.42, 0, 9.428):
            for x, h in [(10.459, 39.58), (5.401, 46.952)]:
                lo = 30.491 if x > 10 else 40.962
                g.box(x * k - 0.242, z - 0.284, x * k + 0.242, z + 0.284, lo, h, STONE)
                g.box(
                    x * k - 0.274,
                    z - 0.331,
                    x * k + 0.274,
                    z + 0.331,
                    h - 0.731,
                    h - 0.472,
                    LIME,
                    MID,
                )
            if z < -2:
                x = k * 10.77
                g.beam((x, z, 29.52), (x, z, 39.33), 0.105, LEAD, MID)
        for i in range(5):
            z = -4.264 - i * 9.428
            for x, y, t in [(10.45, 33.52, 37.26), (5.358, 41.618, 45.10)]:
                if x > 10 and i == 0:
                    continue
                p = frame(-k * pi / 2, (x * k, z, 0))
                for j in [-0.901, 0.901]:
                    arch(g, p, j, y, t, 1.332)
        poly_apse(g, (10.969 * k, -6.46), 3.12, 28.71, 37.742, 39.244, 8, angle=pi / 8)
        for x in (4.76, 10.05):
            g.box(x * k - 0.252, -1.27, x * k + 0.252, -0.662, 32.35, 39.39, STONE)
            g.box(x * k - 0.284, -1.31, x * k + 0.284, -0.587, 38.93, 39.238, LIME)
        # Side cornices sit under the standing seams.
        g.box(5.286 * k - 0.325, -62.277, 5.286 * k + 0.325, 0.231, 46.64, 46.977, LIME)
        g.quad(
            (5.667 * k, 0.281, 46.998),
            (0, 0.281, 50.103),
            (0, -62.444, 50.103),
            (5.667 * k, -62.444, 46.998),
            ZINC,
        )
        for i in range(53):
            z = -i * 1.164
            g.beam((5.664 * k, z, 47.043), (0, z, 50.142), 0.054, LEAD, CLOSE)
    g.quad(
        (-5.473, -62.412, 46.952),
        (-5.473, 0.122, 46.952),
        (5.473, 0.122, 46.952),
        (5.473, -62.412, 46.952),
        SLATE,
        FAR,
    )
    g.tri((-5.46, 0.103, 46.921), (0, 0.103, 50.115), (5.46, 0.103, 46.921), BUFF)
    g.tri(
        (-5.46, -62.371, 46.921), (0, -62.371, 50.115), (5.46, -62.371, 46.921), STONE
    )
    g.beam((0, 0.318, 50.14), (0, -62.447, 50.14), 0.144, LEAD, MID)
    # Crossing and paired transverse chapels.
    g.box(-12.2, -57.37, 12.2, -46.804, 27.68, 46.823, STONE)
    for k in (-1, 1):
        poly_apse(
            g, (12.21 * k, -52.094), 5.633, 27.55, 46.873, 49.071, 12, True, pi / 12
        )
        g.quad(
            (-12.21, -52.094 + 5.556 * k, 46.853),
            (-12.21, -52.094, 49.071),
            (12.21, -52.094, 49.071),
            (12.21, -52.094 + 5.556 * k, 46.853),
            SLATE,
        )
        for z in (-46.8, -57.38):
            if k == 1:
                g.beam((-12.07, z, 46.718), (12.07, z, 46.718), 0.351, LIME)
            p = frame(0 if z > -50 else pi, (8.282 * k, z, 0))
            arch(g, p, 0, 41.619, 45.107, 1.735)
    # Crossing lantern.
    g.post((0, -52.1), 3.212, 48.91, 50.43, GRAY, 0, 16)
    lathe(
        g,
        0,
        -52.1,
        [(50.43, 3.319), (50.97, 1.924), (51.55, 0.207)],
        SLATE,
        0,
        16,
        True,
    )
    # Rear apsidal chapels and sacristy.
    for k in (-1, 1):
        g.box(k * 9.74 - 6.38, -78.915, k * 9.74 + 6.38, -66.746, 26.98, 37.336, STONE)
        g.box(k * 9.74 - 6.52, -79.01, k * 9.74 + 6.52, -66.596, 37.32, 37.692, LIME)
        g.box(k * 9.74 - 6.384, -78.933, k * 9.74 + 6.384, -66.707, 37.69, 38.02, ZINC)
        for z in (-66.715, -78.936):
            p = frame(0 if z > -70 else pi, (k * 9.74, z, 0))
            for j in (-4.65, -2.323, 0, 2.323, 4.65):
                arch(g, p, j, 31.449, 35.067, 1.241)
        p = frame(-k * pi / 2, (k * 16.127, -72.811, 0))
        for j in (-4.44, -1.48, 1.48, 4.44):
            arch(g, p, j, 31.458, 35.13, 1.356)
        g.box(
            11.247 * k - 1.189, -63.32, 11.247 * k + 1.189, -59.97, 28.65, 37.15, STONE
        )
        g.box(
            11.247 * k - 1.32, -63.45, 11.247 * k + 1.32, -59.89, 37.15, 37.464, SLATE
        )
    g.box(-5.441, -86, 5.083, -62.103, 26.471, 44.655, LIME)
    g.box(-5.749, -86.2, 5.37, -62.11, 44.426, 44.689, STONE)
    for k in (-1, 1):
        g.quad(
            (-0.22, -62.18, 47.181),
            (-0.22, -86, 47.181),
            (-0.22 + k * 5.52, -86, 44.635),
            (-0.22 + k * 5.52, -62.18, 44.635),
            ZINC,
        )
        p = frame(-k * pi / 2, (5.094 if k > 0 else -5.459, -82.216, 0))
        for j in (-1.84, 1.84):
            arch(g, p, j, 39.384, 42.849, 1.361)
        for j in range(19):
            v = -62.587 - j * 1.268
            g.beam(
                (-0.22, v, 47.216), (-0.22 + k * 5.52, v, 44.667), 0.061, LEAD, CLOSE
            )
    poly_apse(g, (-0.22, -87), 5.37, 26.24, 44.48, 47.031, 12, True, pi / 12)
    # Lantern at the transition from the nave to the bell tower.
    g.post((-0.219, -63.321), 4.261, 44.461, 47.607, LIME, 0, 12)
    lathe(
        g,
        -0.219,
        -63.321,
        [(47.606, 4.433), (48.621, 3.733), (49.25, 2.417), (49.637, 0.571)],
        ZINC,
        0,
        16,
        True,
    )


def tower(g):
    u = -0.368
    v = -73.9
    for y, t, r, m in [
        (42.4, 52.903, 2.495, STONE),
        (52.903, 53.174, 2.671, LIME),
        (53.174, 53.412, 2.59, SHADE),
        (53.412, 58.514, 2.49, LIME),
        (58.514, 58.729, 2.727, WARM),
        (58.729, 59.031, 2.859, CREAM),
        (59.031, 59.322, 2.728, SLATE),
        (59.321, 60.387, 2.076, STONE),
    ]:
        g.box(u - r, v - r, u + r, v + r, y, t, m)
    for i in range(4):
        a = i * pi / 2
        p = frame(a, (u - 2.502 * sin(a), v + 2.502 * cos(a), 0))
        arch(g, p, 0, 48.618, 50.994, 0.822, 0.019, DARK, False)
        for s in (-1, 1):
            x = 1.011 * s
            arch(g, p, x, 53.831, 57.275, 1.493, 0.046, BLACK, False, FAR)
            for j in range(13):
                y = 54.011 + j * 0.251
                g.quad(
                    p(x - 0.701, 0.088, y),
                    p(x + 0.701, 0.088, y),
                    p(x + 0.701, 0.168, y - 0.12),
                    p(x - 0.701, 0.168, y - 0.12),
                    LEAD,
                    MID,
                )
            for j in range(7):
                x = s * (0.267 + j * 0.313)
                g.beam(p(x, 0.218, 58.471), p(x, 0.246, 58.722), 0.128, WARM, CLOSE)
            g.beam(
                p(s * 2.35, 0.032, 44.318), p(s * 2.35, 0.032, 58.49), 0.285, LIME, FAR
            )
            g.beam(p(s * 2.63, 0.442, 59.378), p(0, 0.442, 62.1), 0.213, LIME, FAR)
        g.tri(
            p(-2.611, 0.412, 59.302), p(2.611, 0.412, 59.302), p(0, 0.412, 62.127), LIME
        )
        for k in (-1, 1):
            g.quad(
                p(k * 2.611, 0.412, 59.302),
                p(k * 2.611, -2.502, 59.302),
                p(0, -2.502, 62.127),
                p(0, 0.412, 62.127),
                SLATE,
            )
        for j in range(24):

            def q(j, r, z, p=p):
                return p(r * cos(j * pi / 12), z, 60.237 + r * sin(j * pi / 12))

            g.quad(
                q(j, 0.537, 0.462),
                q(j, 0.706, 0.462),
                q(j + 1, 0.706, 0.462),
                q(j + 1, 0.537, 0.462),
                CREAM,
                MID,
            )
            g.tri(q(j, 0.537, 0.486), q(j + 1, 0.537, 0.486), q(j, 0, 0.486), IRON)
        g.beam(p(0, 0.511, 60.237), p(-0.286, 0.511, 60.451), 0.069, LIME)
        g.beam(p(0, 0.516, 60.237), p(0.373, 0.516, 60.441), 0.069, LIME)
        for j in range(12):
            ang = j * pi / 6
            g.beam(
                p(0.365 * cos(ang), 0.517, 60.237 + 0.365 * sin(ang)),
                p(0.487 * cos(ang), 0.517, 60.237 + 0.487 * sin(ang)),
                0.041,
                GILT,
                CLOSE,
            )
        x, z, _ = p(2.649, 0.146, 60)
        g.post((x, z), 0.265, 59.822, 59.978, LIME, MID, n=8)
        g.post((x, z), 0.225, 58.932, 60.31, STONE, 0)
        lathe(
            g,
            x,
            z,
            [(60.221, 0.344), (60.482, 0.271), (61.991, 0.031)],
            SLATE,
            0,
            8,
            True,
        )
    lathe(
        g,
        u,
        v,
        [(60.387, 2.869), (61.736, 2.276), (63.8, 1.369), (67.284, 0.107)],
        SLATE,
        0,
        8,
        True,
    )
    for j in range(8):
        a = j * pi / 4
        g.strips(
            [
                (u + r * cos(a), v + r * sin(a), y)
                for y, r in [
                    (60.387, 2.876),
                    (61.736, 2.283),
                    (63.8, 1.377),
                    (67.284, 0.124),
                ]
            ],
            0.071,
            LEAD,
            MID,
        )
    bulb(g, FRONT, (u, v, 67.357), (0.182, 0.182, 0.237), GILT, FAR)
    cross(g, u, v, 67.349, 1.613)


def gardens(g):
    # The OSM fence (way 143323953) follows both narrow side gardens.
    # Keep a generous ungated approach in front of the steps.
    tiles = [
        q
        for _, l, _, _, _, q in nearby(
            ROOT, (4028, -4055, 4115, -3940), include_relief=False
        )
        if l == 0
    ]
    terrain = GroundQuery(tiles)

    def y(x, v):
        h = terrain.height(*world([x, v]))
        assert 26 < h < 33
        return h

    for k in (-1, 1):
        outside = [
            (10.47 * k, 2.496),
            (17.634 * k, 2.496),
            (18.926 * k, 1.112),
            (17.887 * k, -47.434),
        ]
        for a, b in pairwise(outside):
            n = round(np.linalg.norm(np.subtract(a, b)) / 2.481)
            for i in range(n):
                # Independent bases let the wall follow the slope of the street.
                p, q = np.linspace(a, b, n + 1)[i : i + 2]
                base = (y(*p) + y(*q)) / 2
                for rise, w, depth, m, lod in [
                    (0.106, 0.361, 0.512, MORTAR, FAR),
                    (0.409, 0.42, 0.109, STONE, FAR),
                    (0.691, 0.051, 0.096, IRON, MID),
                    (1.777, 0.068, 0.095, IRON, MID),
                    (1.934, 0.05, 0.052, IRON, CLOSE),
                ]:
                    g.beam((*p, base + rise), (*q, base + rise), w, m, lod, depth, True)
                g.beam(
                    (*p, base + 0.382), (*p, base + 2.145), 0.077, IRON, MID, ends=True
                )
                for u, v in np.linspace(p, q, 10)[1:-1]:
                    g.beam((u, v, base + 0.445), (u, v, base + 2.014), 0.029, IRON, 67)
                if i % 4 == 0 or i == n - 1:
                    g.post(p, 0.141, base - 0.24, base + 1.91, STONE, MID)
                    g.post(p, 0.188, base + 1.91, base + 2, CREAM, MID)
                    bulb(
                        g,
                        FRONT,
                        (*p, base + 2.109),
                        (0.136, 0.136, 0.15),
                        WARM,
                        CLOSE,
                        8,
                        4,
                    )

        def planting(a, b, v, k=k):
            x = k * (a + b) * 0.5
            z = v
            h = y(x, v)
            r = abs(a - b) * 0.5
            g.box(x - r, z - 0.556, x + r, z + 0.556, h - 0.271, h + 0.176, WARM, MID)
            g.box(
                x - r + 0.071,
                z - 0.481,
                x + r - 0.071,
                z + 0.481,
                h + 0.164,
                h + 0.611,
                (31, (77, 100, 47), 23),
                MID,
            )
            for i in range(5):
                u = x + r * (i - 2) * 0.358
                bulb(
                    g,
                    FRONT,
                    (u, z + 0.138 * sin(i), h + 0.575),
                    (0.341, 0.377, 0.225 + 0.161 * cos(i)),
                    (31, (69 + i * 6, 101 + i * 5, 54), 23),
                    CLOSE,
                )

        planting(10.591, 13.43, 1.23)
        planting(13.587, 17.392, 1.23)
        for j in range(11):
            t = -11.324 - j * 3.018
            x0 = k * 11.093
            x1 = k * 14.622
            t0 = t - 1.397
            t1 = t + 1.397
            g.quad(
                (x0, t0, y(x0, t0) + 0.141),
                (x1, t0, y(x1, t0) + 0.141),
                (x1, t1, y(x1, t1) + 0.141),
                (x0, t1, y(x0, t1) + 0.141),
                (31, (112, 128, 76), 22),
                MID,
            )
            for v in (t0, t1):
                g.beam(
                    (x0, v, y(x0, v) + 0.071),
                    (x1, v, y(x1, v) + 0.071),
                    0.114,
                    LIME,
                    CLOSE,
                    0.196,
                )
            g.beam(
                (x1, t0, y(x1, t0) + 0.049),
                (x1, t1, y(x1, t1) + 0.049),
                0.148,
                STONE,
                MID,
                0.214,
            )
            for i in (-1, 0, 1):
                x = k * (12.987 + 0.638 * cos(i + j))
                z = t + i * 0.719
                h = y(x, z)
                bulb(
                    g,
                    FRONT,
                    (x, z, h + 0.391),
                    (0.82, 0.671, 0.682 + 0.273 * cos(j - i)),
                    (31, (72 + j, 99 + j * 2, 53), 23),
                    CLOSE,
                    8,
                    5,
                )
        # Flanking doors and their two short outside stair runs.
        p = frame(-k * pi / 2, (12.446 * k, -61.621, 0))
        arch(g, p, 0, 31.42, 34.06, 1.952, 0.082, WOOD, False, FAR)
        for j in range(11):
            a, b = sorted((12.37 * k, (12.875 + 0.315 * j) * k))
            g.box(a, -62.996, b, -60.26, 28.514, 31.509 - 0.189 * j, STONE)
        for j in (-1, 1):
            g.beam(
                p(1.184 * j, 0.486, 32.4), p(1.184 * j, 3.575, 30.571), 0.075, IRON, MID
            )
            for i in range(4):
                g.beam(
                    p(1.184 * j, 0.493 + i, 31.309 - 0.593 * i),
                    p(1.184 * j, 0.493 + i, 32.412 - 0.593 * i),
                    0.058,
                    IRON,
                    MID,
                )
        # Gravel strips beneath the upper windows.
        for z in (-47.917, -57.42):
            x = k * 10.817
            g.beam((x, z, 29.313), (x, z, 46.692), 0.128, LEAD, MID)
    # Ceremonial iron grilles either side of the open central entrance.
    for k in (-1, 1):
        for j in range(2):
            x = k * (3.897 + j * 1.704)
            g.beam(
                (x - 0.825, 2.618, 31.263), (x + 0.825, 2.618, 31.263), 0.056, IRON, MID
            )
            g.beam(
                (x - 0.825, 2.618, 32.72), (x + 0.825, 2.618, 32.72), 0.056, IRON, MID
            )
            for i in range(9):
                u = x - 0.825 + i * 0.20625
                g.beam((u, 2.618, 31.081), (u, 2.618, 32.91), 0.037, IRON, CLOSE)
                bulb(
                    g, FRONT, (u, 2.618, 32.959), (0.044, 0.044, 0.091), IRON, 48, 5, 3
                )


def church():
    g = Mesh(world)
    portal(g)
    facade(g)
    nave(g)
    tower(g)
    gardens(g)
    return g


def build(base=None):
    text = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        text[
            text.index("districtFiles") : text.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, names[: names.index("menilmontant.ikh") + 1])
    if base:
        assert base >= patch.base
        patch.base = patch.next = base
    # The adjoining town hall layer owns the remaining 77 triangles of the
    # portal, stored beside the mairie in block 14085, connected component 17.
    for i, l, d, s, b, q in nearby(ROOT, (4032, -4060, 4118, -3940)):
        if i == 6946:
            u, v = local(q["p"].mean(axis=1)[:, ::2]).T
            mask = (abs(u) < 10.3) & (v < 1) & (v > -76)
            assert mask.sum() == 12
        elif i == 14084:
            mask = components(q) == 35
            assert mask.sum() == 1007
        elif i == 14116:
            mask = np.isin(components(q), [3, 4, 5, 8])
            assert mask.sum() == 88
        else:
            continue
        patch.replace(i, len(q), s, l, d, q[~mask])
    assert len(patch.records) == 3
    model = church()
    verify(model)
    # Continuous axis-aligned sweep through the real entrance, including
    # all close-range meshes, up to 60 cm in front of the wooden door.
    from paris_douze_aligre.verify import boxes

    faces = np.vstack([q["p"] for _, _, q in model.emit()]).astype(float)
    faces[:, :, ::2] = local(faces[:, :, ::2])
    boxes(faces, (-1.91, 32.20, -2.61), (1.91, 36.16, 4.2), "Portal")
    assert faces[:, :, 1].max() < 69.1
    assert np.abs(faces[:, :, 0]).max() < 19.5
    patch.add(model, limit=3270)
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--output", type=Path, default=ROOT / "clignancourt.ikh")
    parser.add_argument("--base", type=int)
    args = parser.parse_args()
    patch = build(args.base)
    if args.check:
        check(patch, args.output)
    else:
        patch.save(args.output)
