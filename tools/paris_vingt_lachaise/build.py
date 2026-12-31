"""Père-Lachaise: architecture tied to the game terrain and georeferenced plot lines."""

import argparse
import itertools
import json
import re
import zlib
from math import cos, pi, sin, tau
from pathlib import Path

import numpy as np
import shapely as sh
from paris_architecture import ROOT, VERTEX
from paris_cite_letters import inscription
from paris_est68.existing import active
from paris_est68.trees import GroundQuery
from paris_halles import Overlay, encode
from paris_halles_mesh import (
    CLOSE,
    IRON,
    LIME,
    MID,
    SHADE,
    SLATE,
    STONE,
    WARM,
    ZINC,
    Mesh,
)
from paris_onze.venues import world
from paris_onze_eglises.build import check, components
from scipy.spatial import cKDTree

PATINA = (0, (98, 138, 130))
LEAD = (0, (45, 70, 69))
DOOR = (0, (49, 52, 54))
LIGHT = (21, (235, 222, 193))
GRAY = (21, (156, 154, 143))
RUST = (21, (152, 121, 94))
OCHRE = (0, (183, 145, 86))
GATE = (7296.08, -291.98)
CHAPEL = (7558.78, -428.62)
WEST = (-0.885, 0.465)
AXIS = world(GATE, WEST)


def facade(g, x, z, y, w, h, mat, reach=MID):
    g.quad(
        (x - w / 2, z, y),
        (x - w / 2, z, y + h),
        (x + w / 2, z, y + h),
        (x + w / 2, z, y),
        mat,
        reach,
    )


def arch(g, x, z, y, r, thick, mat, steps=16, end=pi, reach=MID):
    def pt(j, r):
        t = end * j / steps
        return (x + cos(t) * r, z, y + sin(t) * r)

    for j in range(steps):
        if thick >= r:
            g.tri((x, z, y), pt(j, r), pt(j + 1, r), mat, reach)
        else:
            g.quad(
                pt(j, r - thick),
                pt(j, r),
                pt(j + 1, r),
                pt(j + 1, r - thick),
                mat,
                reach,
            )


def portal():
    g = Mesh(AXIS)
    h = 29.14
    for side in (-1, 1):
        x = side * 3.48
        g.box(x - 1.11, -0.72, x + 1.11, 0.72, h - 0.7, h + 6.32, LIME)
        for j in range(18):

            def a(i, z, x=x):
                return (
                    x + 1.11 * cos(pi * i / 18),
                    z,
                    h + 6.32 + 1.11 * sin(pi * i / 18),
                )

            g.quad(a(j, -0.72), a(j, 0.72), a(j + 1, 0.72), a(j + 1, -0.72), STONE)
            for z in (-0.72, 0.72):
                g.tri(
                    (x, z, h + 6.32),
                    a(j, z),
                    a(j + 1, z),
                    LIGHT if j % 5 == 1 else LIME,
                )
        for lo, hi, b, m in [
            (-0.72, 1.58, 1.22, GRAY),
            (1.58, 1.68, 1.27, LIME),
            (1.68, 2.4, 1.17, STONE),
            (2.4, 2.48, 1.21, WARM),
        ]:
            g.box(x - b, -0.84, x + b, 0.84, h + lo, h + hi, m)
        for j in range(1, 7):
            facade(g, x, 0.732, h + 2.48 + j * 0.49, 2.18, 0.018, GRAY, CLOSE)
        # Hourglass inside a wreath, with opposed feathers and inverted torches.
        y = h + 6.29
        for r, d, m in [
            (0.94, 0.747, STONE),
            (0.85, 0.76, LIGHT),
            (0.62, 0.776, SHADE),
            (0.52, 0.793, WARM),
        ]:
            arch(g, x, d, y, r, r, m, 32, tau)
        for i in range(32):
            a = tau * i / 32
            g.beam(
                (x + 0.705 * cos(a), 0.8, y + 0.705 * sin(a)),
                (x + 0.803 * cos(a + 0.10), 0.815, y + 0.803 * sin(a + 0.10)),
                0.067,
                LIME,
                CLOSE,
            )
        for k in (-1, 1):
            g.tri(
                (x, 0.831, y),
                (x - 0.109, 0.831, y + k * 0.231),
                (x + 0.109, 0.831, y + k * 0.231),
                LIGHT,
            )
            g.beam(
                (x - 0.175, 0.841, y + k * 0.25),
                (x + 0.175, 0.841, y + k * 0.25),
                0.049,
                LIME,
                CLOSE,
            )
            for j in range(4):
                g.beam(
                    (x + k * 0.147, 0.84, y + 0.027),
                    (x + k * (0.46 - 0.052 * j), 0.85, y + 0.205 - 0.09 * j),
                    0.06,
                    LIGHT,
                    CLOSE,
                )
            X = x + 0.99 * k
            g.post((X, 0.79), 0.069, h + 3.99, h + 6.22, WARM, MID)
            for j in range(4):
                g.post(
                    (X, 0.8),
                    0.121,
                    h + 4.03 + j * 0.6,
                    h + 4.14 + j * 0.6,
                    LIGHT,
                    CLOSE,
                )
        for j in range(23):
            t = (j - 11) / 11
            g.beam(
                (x + t * 0.976, 0.805, h + 4.6 + 0.64 * t * t),
                (x + t * 0.954, 0.817, h + 4.5 + 0.66 * t * t),
                0.112,
                STONE if j % 3 else LIME,
                CLOSE,
            )
        words = (
            ("SPES ILLORUM", "IMMORTALITATE", "PLENA EST")
            if side < 0
            else ("QUI CREDIT IN ME", "ETIAM SI MORTUUS", "FUERIT VIVET")
        )
        for j, w in enumerate(words):
            inscription(
                g,
                lambda u, z, y, x=x: (x + u, z, y),
                w,
                h + 3.55 - 0.201 * j,
                0.761,
                0.023,
                IRON,
                49,
            )
        # Central opening remains clear up to the openwork frieze.
        x = side * 2.332
        g.box(x - 0.109, -0.46, x + 0.109, 0.74, h - 0.3, h + 5.73, PATINA)
        for j in range(9):
            g.box(
                x - 0.123,
                -0.473,
                x + 0.123,
                0.755,
                h + 0.14 + 0.51 * j,
                h + 0.196 + 0.51 * j,
                LEAD,
                MID,
            )
        g.box(x - 0.072, -2.61, x + 0.072, -0.411, h, h + 4.46, PATINA)
        for i in range(3):
            g.box(
                x - 0.092,
                -2.57 + i * 0.724,
                x + 0.092,
                -1.92 + i * 0.724,
                h + 0.36,
                h + 4.21,
                LEAD,
                MID,
            )
        # The concave wings meet the kinks of the cadastral wall.
        wing = [
            (4.5, 0),
            (5.8, 0.08),
            (7.7, 0.67),
            (9.4, 1.65),
            (10.85, 3.15),
            (11.94, 5.08),
            (12.48, 7.23),
            (12.65, 9.3),
        ]
        if side < 0:
            wing = [
                (4.5, 0),
                (6, 0.1),
                (7.5, 0.4),
                (8.9, 0.95),
                (10.5, 2.05),
                (11.88, 3.54),
                (12.8, 5.75),
                (13.06, 8.52),
            ]
        for i, ((a, b), (c, d)) in enumerate(itertools.pairwise(wing)):
            for y0, y1, w, m in [
                (-1, 1.54, 0.99, GRAY),
                (1.54, 1.7, 1.03, LIME),
                (1.7, 2.37, 0.91, STONE),
                (2.37, 2.5, 0.95, WARM),
                (2.5, 5.41, 0.84, STONE if i % 2 else LIME),
                (5.41, 5.57, 0.96, LIME),
            ]:
                g.beam(
                    (side * a, b, h + (y0 + y1) / 2),
                    (side * c, d, h + (y0 + y1) / 2),
                    w,
                    m,
                    0,
                    y1 - y0,
                    True,
                )
            g.post((side * c, d), 0.431, h - 0.72, h + 5.52, STONE, 0)
        if side > 0:
            g.box(3.43, 0.847, 4.074, 0.985, h + 1.471, h + 2.249, LEAD, MID)
            for i in range(5):
                facade(
                    g, 3.762, 0.994, h + 1.622 + i * 0.089, 0.391, 0.019, LIME, CLOSE
                )
        for j in range(3):
            u = side * (2.93 + j * 0.51)
            v = 3.1 + j * 1.94
            g.post((u, v), 0.15, h - 0.9, h + 0.45 - 0.08 * j, STONE, MID)
            if j:
                g.strips(
                    [
                        (u - side * 0.51, v - 1.94, h + 0.47 - 0.08 * j),
                        (u - side * 0.255, v - 0.97, h + 0.22 - 0.08 * j),
                        (u, v, h + 0.38 - 0.08 * j),
                    ],
                    0.027,
                    IRON,
                    CLOSE,
                )
    for a in (4.72, 5.48, 5.58):
        g.box(-2.405, 0.474, 2.405, 0.72, h + a, h + a + 0.08, PATINA, 0, bottom=True)
    for i in range(-2, 3):
        x = i * 0.861
        arch(g, x, 0.623, h + 5.135, 0.338, 0.043, LEAD, 24, tau)
        arch(g, x, 0.65, h + 5.135, 0.283, 0.03, PATINA, 24, tau)
        for k in range(8):
            a = k * tau / 8
            g.beam(
                (x, 0.622, h + 5.135),
                (x + 0.27 * cos(a), 0.625, h + 5.135 + 0.27 * sin(a)),
                0.044,
                PATINA,
                CLOSE,
            )
        for dx in (-0.428, 0.428):
            if i != 2 and dx > 0:
                continue
            g.beam(
                (x + dx, 0.61, h + 4.76), (x + dx, 0.61, h + 5.5), 0.084, PATINA, MID
            )
    return g


def gable(g, x, z, w, d, y, rise, material, roof):
    for t in (z - d, z + d):
        g.tri((x - w, t, y), (x + w, t, y), (x, t, y + rise), material)
    for k in [-w, w]:
        g.quad(
            (x + k, z + d, y),
            (x + k, z - d, y),
            (x, z - d, y + rise),
            (x, z + d, y + rise),
            roof,
        )


def cross(g, x, z, y, r, mat):
    g.beam((x, z, y - 0.08), (x, z, y + r), r * 0.108, mat, MID, ends=True)
    g.beam(
        (x - r * 0.36, z, y + r * 0.665),
        (x + r * 0.36, z, y + r * 0.665),
        r * 0.107,
        mat,
        MID,
        ends=True,
    )


def chapelle():
    g = Mesh(world(CHAPEL, WEST))
    h = 58.24
    for w, d, a, b, m in [
        (5.44, 10.43, -3, 0.61, WARM),
        (5.51, 10.46, 0.61, 0.86, LIME),
        (5.21, 10.1, 0.86, 9.25, STONE),
        (5.38, 10.36, 9.25, 9.56, LIME),
        (5.46, 10.42, 9.56, 9.73, SHADE),
        (5.68, 10.65, 9.73, 10.08, LIME),
    ]:
        g.box(-w, -d, w, d, h + a, h + b, m)
    gable(g, 0, 0, 5.7, 10.63, h + 10.06, 2.31, LIME, ZINC)
    cross(g, 0, 10.35, h + 12.33, 1.48, LIME)
    for i in range(15):
        g.box(-2.26, 10.3, 2.26, 10.9 + 0.35 * i, h - 1.78, h + 0.90 - i * 0.156, STONE)
    facade(g, 0, 10.132, h + 0.86, 3.05, 5.52, SHADE)
    facade(g, 0, 10.15, h + 0.90, 2.77, 5.2, LEAD)
    for k in (-1, 1):
        g.box(k * 4.68 - 0.45, 10.03, k * 4.68 + 0.45, 10.28, h + 0.78, h + 9.26, LIME)
        g.box(k * 1.61 - 0.17, 10.07, k * 1.61 + 0.17, 10.321, h + 0.86, h + 6.25, LIME)
        g.beam((k * 5.77, 10.71, h + 10.02), (0, 10.71, h + 12.37), 0.29, LIME, 0)
        g.beam((k * 4.76, 10.654, h + 10.19), (0, 10.654, h + 12.09), 0.118, WARM, MID)
        for i in range(3):
            facade(g, k * 0.687, 10.17, h + 1.04 + 1.67 * i, 1.16, 1.47, IRON)
            facade(g, k * 0.687, 10.185, h + 1.12 + 1.67 * i, 1.0, 1.30, LEAD)
        for i in range(5):
            z = i * 3.88 - 7.76
            g.box(
                k * 5.21 - 0.15,
                z - 0.311,
                k * 5.21 + 0.15,
                z + 0.311,
                h + 0.7,
                h + 9.34,
                LIME,
            )
            if i == 4:
                continue
            g.wall(
                (k * 5.224, z + 0.95),
                (k * 5.224, z + 2.92),
                h + 4.09,
                h + 7.61,
                IRON,
                MID,
            )
            for j in range(3):
                g.beam(
                    (k * 5.26, z + 1.42 + 0.49 * j, h + 4.09),
                    (k * 5.26, z + 1.42 + 0.49 * j, h + 7.61),
                    0.065,
                    GRAY,
                    CLOSE,
                )
    for i in range(-14, 15):
        x = i * 0.32
        y = h + 11.91 - abs(x) * 0.405
        g.box(x - 0.078, 10.611, x + 0.078, 10.79, y - 0.24, y, WARM, CLOSE)
    for i in range(3):
        g.box(
            -1.89 - 0.11 * i,
            10,
            1.89 + 0.11 * i,
            10.42 + 0.08 * i,
            h + 6.18 + 0.16 * i,
            h + 6.34 + 0.16 * i,
            LIME if i != 1 else SHADE,
            MID,
        )
    return g


CRYPT = world((7787, -556), (0.423, 0.906))


def crematorium():
    g = Mesh(CRYPT)
    h = 68.38
    # Granite courses, striped stonework and gabled entrance.
    g.box(-10.2, -11.3, 10.6, 0.5, h - 2.8, h + 13.8, WARM)
    g.box(-11.74, -0.49, 12, 12.41, h - 2.8, h + 12.73, LIME)
    g.box(-5.84, 11.8, 5.84, 13.43, h - 1.6, h + 15.93, LIME)
    for i in range(13):
        y = h + 2.25 + i * 1.033
        if i < 10:
            facade(g, 0.13, 12.44, y, 23.77, 0.429, GRAY, 0)
            for x in (-11.76, 12.02):
                g.wall((x, -0.49), (x, 12.42), y, y + 0.429, GRAY, MID)
        if i < 10:
            for x in (-4.976, 4.976):
                facade(g, x, 13.46, y, 1.713, 0.429, GRAY, 0)
        else:
            facade(g, 0, 13.46, y, 11.69, 0.429, GRAY, 0)
    g.box(-11.86, -0.58, 12.12, 12.54, h + 1.88, h + 2.1, STONE)
    g.box(-5.99, 11.94, 5.99, 13.53, h + 1.88, h + 2.1, STONE)
    gable(g, 0.13, 5.95, 12.17, 6.69, h + 12.688, 4.42, LIME, SLATE)
    gable(g, 0, 12.82, 5.87, 0.76, h + 15.91, 2.28, LIGHT, ZINC)
    for k in (-1, 1):
        g.beam((k * 5.87, 13.64, h + 15.95), (0, 13.64, h + 18.28), 0.29, STONE, 0)
        g.beam(
            (k * 12.01, 12.61, h + 12.78), (k * 5.82, 12.61, h + 15.08), 0.28, GRAY, 0
        )
        for i in range(11):
            x = k * (0.28 + i * 0.50)
            y = h + 18 - abs(x) * 0.394
            g.box(x - 0.142, 13.52, x + 0.142, 13.79, y - 0.24, y, GRAY, CLOSE)
        for x in [k * 8.6, k * 10]:
            facade(g, x, 12.478, h + 0.03, 1.12, 1.59, IRON, MID)
        facade(g, k * 8.24, 12.494, h + 7.13, 0.77, 1.85, DOOR)
        arch(g, k * 8.24, 12.494, h + 8.98, 0.386, 0.4, DOOR)
        arch(g, k * 8.24, 12.526, h + 8.98, 0.625, 0.24, LIGHT)
        for j in range(3):
            z = 3.1 + j * 2.86
            x = 12.05 if k == 1 else -11.79
            g.wall((x, z - 0.81), (x, z + 0.81), h + 4, h + 10.72, IRON, MID)
            for s in (-0.88, 0.88):
                g.beam((x, z + s, h + 4), (x, z + s, h + 10.81), 0.17, LIGHT, MID)
    for j in range(13):
        g.box(
            -4.39 - 0.06 * j,
            13.15,
            4.39 + 0.06 * j,
            14.12 + 0.31 * j,
            h - 1,
            h + 1.923 - 0.17 * j,
            STONE,
        )
    for j in range(-1, 2):
        x = 2.62 * j
        facade(g, x, 13.476, h + 1.91, 2.53, 7.36, DOOR, 0)
        arch(g, x, 13.48, h + 9.26, 1.28, 1.28, DOOR, 22)
        arch(g, x, 13.54, h + 9.26, 1.45, 0.223, LIGHT, 22)
        facade(g, x, 13.514, h + 7.22, 2.26, 0.49, IRON)
        for i in range(-2, 3):
            a = x + 0.371 * i
            g.beam(
                (a, 13.519, h + 7.68),
                (a, 13.519, h + 10.465 - 0.107 * i * i),
                0.069,
                IRON,
                CLOSE,
            )
    for x in [-3.93, -1.31, 1.31, 3.93]:
        g.post((x, 13.725), 0.316, h + 1.81, h + 9.06, LIGHT, 0, 14)
        for y, r, t, m in [
            (1.9, 0.45, 0.34, STONE),
            (2.24, 0.386, 0.136, LIME),
            (8.64, 0.385, 0.24, LIME),
            (8.88, 0.457, 0.36, LIGHT),
        ]:
            g.post((x, 13.725), r, h + y, h + y + t, m, MID, 12)
    for y, m in [(10.96, SHADE), (11.22, LIME), (11.55, GRAY), (11.74, LIGHT)]:
        g.box(-4.56, 13.39, 4.56, 14.32, h + y, h + y + 0.22, m)
    arch(g, 0, 13.504, h + 11.95, 3.98, 3.98, SHADE, 32)
    for j in range(25):

        def pt(i, r):
            return r * cos(i * pi / 25), 13.56, h + 11.95 + r * sin(i * pi / 25)

        g.quad(
            pt(j, 3.37),
            pt(j, 4.24),
            pt(j + 1, 4.24),
            pt(j + 1, 3.37),
            LIGHT if j % 2 else GRAY,
            MID,
        )
    arch(g, 0, 13.63, h + 11.95, 3.46, 0.17, LIGHT, 32)
    arch(g, 0, 13.713, h + 13.29, 1.21, 1.21, LIME, 24, tau)
    arch(g, 0, 13.776, h + 13.29, 0.85, 0.85, STONE, 24, tau)
    for k in (-1, 1):
        for j in range(5):
            g.beam(
                (0.78 * k, 13.693, h + 13.13),
                ((2.8 - 0.22 * j) * k, 13.776, h + 13.72 - 0.33 * j),
                0.28,
                LIGHT,
                CLOSE,
            )
    # Mosaic dome, copper ribs and two chimney stacks at the rear.
    g.post((0, -0.7), 8.51, h + 11.3, h + 17.1, STONE, 0, 40)
    g.post((0, -0.7), 8.74, h + 16.76, h + 17.13, LIGHT, 0, 40)
    for i in range(48):

        def pt(i, j, off=0):
            a = tau * i / 48
            b = pi * j / 20
            r = 8.54 * cos(b) + off
            return r * cos(a), -0.7 + r * sin(a), h + 17.13 + 6.165 * sin(b)

        for j in range(10):
            m = (OCHRE, WARM, LIME, GRAY, STONE)[(i // 2 + j // 2) % 5]
            g.quad(pt(i, j), pt(i + 1, j), pt(i + 1, j + 1), pt(i, j + 1), m)
        if i % 3 == 0:
            g.strips([pt(i, j, 0.041) for j in range(11)], 0.113, LEAD, MID)
            g.beam(pt(i, 0, 0.259), pt(i, 1, 0.38), 0.371, PATINA, MID)
    g.post((0, -0.7), 0.68, h + 23.1, h + 23.7, LEAD, 0, 12)
    g.post((0, -0.7), 0.23, h + 23.7, h + 24.57, OCHRE, 0, 12)
    for k in (-1, 1):
        for a, b, r, m in [
            (12, 19, 1.42, WARM),
            (19, 19.5, 1.54, STONE),
            (19.5, 22, 0.95, STONE),
            (22, 22.58, 1.09, IRON),
        ]:
            g.post((k * 6.53, -8.6), r, h + a, h + b, m, 0, 16)
    return g


def cloister():
    g = Mesh(CRYPT)
    # Each L-shaped gallery follows one side of the court. Keep all four gaps.
    for s in (-1, 1):
        for axis, a, b, c, k in [
            (0, -42, -10, 33.42, s),
            (0, -0.38, 29, 33.42, s),
            (1, 4.6, 33, 26.9, 1),
            (1, 18.55, 33, 37.94, -1),
        ]:

            def U(u, v, s=s, c=c, axis=axis, k=k):
                return (s * (c + v), u) if not axis else (s * u, k * (c + v))

            def box(a, b, v, w, y, t, m, reach=0):
                x, z = U(a, v)
                X, Z = U(b, w)
                g.box(
                    min(x, X),
                    min(z, Z),
                    max(x, X),
                    max(z, Z),
                    y,
                    t,
                    m,
                    reach,
                    bottom=y > 69,
                )

            box(a, b, 4.72, 5.45, 65, 75.44, STONE)
            box(a, b, -0.31, 5.63, 74.59, 75.13, LIME)
            box(a - 0.03, b + 0.03, -0.48, 5.72, 75.13, 75.49, GRAY)
            box(a, b, -0.09, 5.51, 75.49, 75.68, SLATE)
            n = round((b - a) / 3.48)
            d = (b - a) / n
            for i in range(n + 1):
                u = a + i * d
                box(u - 0.29, u + 0.29, -0.16, 0.54, 65, 73.43, STONE)
                for y, h in ((69, 0.275), (72.68, 0.22)):
                    box(u - 0.37, u + 0.37, -0.24, 0.61, y, y + h, LIME, MID)
                if i == n:
                    continue
                for j in range(10):

                    def p(m, r, u=u, d=d):
                        ang = m * pi / 10
                        return (
                            *U(u + 0.5 * d - r * cos(ang), -0.126),
                            72.81 + r * sin(ang),
                        )

                    def cap(m, d=d):
                        x, z, _ = p(m, 0.5 * d - 0.286)
                        return x, z, 74.68

                    r = 0.5 * d - 0.286
                    g.quad(p(j, r), p(j + 1, r), cap(j + 1), cap(j), STONE)
                    g.beam(p(j, r), p(j + 1, r), 0.187, LIME, MID)
                for j in range(6):
                    box(
                        u + 0.09,
                        u + d - 0.08,
                        4.61,
                        4.76,
                        68.62 + 0.781 * j,
                        69.28 + 0.781 * j,
                        GRAY,
                        CLOSE,
                    )
    return g


def thiers():
    # Western portico. The outline is OSM 156649519. The LiDAR roof tops at 72.38.
    g = Mesh(world((7564.33, -414.17), WEST))
    h = 57.24
    for w, b, a, y, t, m in [
        (4.39, -7.12, 6.12, -2.61, 1.08, GRAY),
        (4.51, -7.21, 6.29, 1.08, 1.31, LIME),
        (4.32, -7.09, 6.06, 1.31, 11.07, LIME),
        (4.51, -7.25, 6.21, 11.07, 11.33, WARM),
        (4.43, -7.18, 6.14, 11.33, 12.76, STONE),
        (4.72, -7.39, 6.38, 12.76, 13.07, LIGHT),
        (4.76, -7.42, 6.44, 13.07, 13.39, WARM),
        (3.98, -6.8, 5.84, 13.39, 14.53, LIME),
    ]:
        g.box(-w, b, w, a, h + y, h + t, m)
    gable(g, 0, -0.52, 4.07, 6.42, h + 14.52, 0.68, LIME, ZINC)
    for i in range(10):
        g.box(-1.91, 6, 1.91, 6.45 + 0.32 * i, h - 1.6, h + 1.31 - i * 0.164, STONE)
    for k in (-1, 1):
        x = 3.176 * k
        for r, b, y, t, m in [
            (1.182, 7.44, -1.8, 1.22, WARM),
            (1.268, 7.52, 1.22, 1.46, STONE),
            (1.157, 7.32, 1.46, 2.38, LIGHT),
            (1.22, 7.42, 2.38, 2.66, SHADE),
            (1.205, 7.4, 10.43, 11.03, LIGHT),
            (1.273, 7.49, 11.03, 11.39, WARM),
            (1.173, 7.35, 11.39, 12.7, LIME),
            (1.365, 7.58, 12.7, 13.07, SHADE),
            (1.39, 7.61, 13.07, 13.33, LIGHT),
            (1.06, 7.1, 13.33, 14.22, STONE),
        ]:
            g.box(x - r, 5.82, x + r, b, h + y, h + t, m)
        for s in (-0.575, 0.575):
            a = x + s
            g.post((a, 6.714), 0.415, h + 2.66, h + 10.33, LIGHT, 0, 14)
            for y, r, t, m in [
                (2.66, 0.537, 0.21, LIME),
                (2.87, 0.493, 0.16, LIGHT),
                (9.63, 0.465, 0.116, WARM),
                (9.75, 0.532, 0.35, LIME),
                (10.1, 0.566, 0.338, STONE),
            ]:
                g.post((a, 6.714), r, h + y, h + y + t, m, MID, 12)
            for i in range(9):
                u = tau * i / 9
                g.beam(
                    (a + 0.403 * cos(u), 6.714 + 0.403 * sin(u), h + 9.68),
                    (a + 0.601 * cos(u), 6.714 + 0.601 * sin(u), h + 10.21),
                    0.106,
                    LIGHT,
                    CLOSE,
                )
        for i in (-4.65, 4.05):
            g.box(
                k * 4.29 - 0.17,
                i - 0.38,
                k * 4.29 + 0.17,
                i + 0.38,
                h + 1.31,
                h + 11.03,
                STONE,
            )
        for j in range(15):
            y = pi * j / 15

            def p(a, r, k=k):
                return (k * 4.378, -0.29 + cos(a) * r, h + 7.13 + r * sin(a))

            g.tri(p(0, 0), p(y, 2.41), p(y + pi / 15, 2.41), LEAD, MID)
            g.beam(p(y, 2.47), p(y + pi / 15, 2.47), 0.209, STONE, MID)
        g.beam(
            (k * 4.372, -3.22, h + 7.08), (k * 4.372, 2.67, h + 7.08), 0.24, WARM, MID
        )
        for i in range(10):
            u = x + (i - 4.5) * 0.255
            g.box(u - 0.069, 7.3, u + 0.069, 7.58, h + 12.44, h + 12.78, STONE, CLOSE)
        for y in (1.3, 1.8):
            g.box(k * y - 0.145, 6, k * y + 0.145, 6.371, h + 1.31, h + 7, STONE, MID)
        for i in range(3):
            facade(g, k * 0.541, 6.132, h + 1.51 + i * 1.52, 0.88, 1.341, DOOR, CLOSE)
    facade(g, 0, 6.11, h + 1.31, 2.4, 4.9, LEAD, 0)
    arch(g, 0, 6.101, h + 6.84, 1.951, 1.951, SHADE, 24)
    for i in range(3):
        arch(
            g,
            0,
            6.204 + i * 0.06,
            h + 6.84,
            1.676 + 0.173 * i,
            0.181,
            LIGHT if i != 1 else WARM,
            24,
        )
    for k in (-1, 1):
        for j in range(4):
            g.beam(
                (0, 6.182, h + 7.03),
                (k * (1.56 - 0.17 * j), 6.218, h + 7.3 - 0.13 * j),
                0.18,
                LIME,
                CLOSE,
            )
    arch(g, 0, 6.252, h + 7.432, 0.522, 0.52, LIME, 24, tau)
    g.box(-1.63, 6, 1.63, 6.45, h + 6.08, h + 6.413, LIME)
    g.box(-0.292, 6.06, 0.292, 6.54, h + 8.54, h + 9.484, LIGHT)
    g.box(-1.91, 6.04, 1.91, 6.873, h + 12.66, h + 12.987, SHADE)
    g.box(-2.024, 6.05, 2.024, 6.735, h + 12.995, h + 14.765, STONE)
    facade(g, 0, 6.756, h + 13.455, 3.126, 0.775, LEAD)
    inscription(
        g, lambda u, z, y: (u, z, y), "THIERS", h + 13.641, 6.78, 0.082, LIME, 82
    )
    return g


def memorial(H):
    g = Mesh(lambda p: p)
    line = np.array(
        json.loads(Path(__file__).with_name("plan.json").read_text())["boundary"]
    )
    # Keep every change of bearing, sampling at close intervals on the hill.
    for side, p in [
        (-1, [AXIS((-13.06, 8.52)), *line[116:123]]),
        (1, [AXIS((12.65, 9.3)), line[88], line[87]]),
    ]:
        for j, (s, t) in enumerate(itertools.pairwise(p)):
            n = max(1, round(np.linalg.norm(t - s) / 3.35))
            dx, dz = (t - s) / np.linalg.norm(t - s)
            out = np.array([dz, -dx]) * (-side)

            def location(u, v, y, s=s, t=t, out=out):
                a = s + (t - s) * u + out * v
                return (*a, H.height(*a) + y)

            for i in range(n):
                a = i / n
                b = (i + 1) / n
                for y0, y1, w, m in [
                    (-0.78, 4.21, 0.64, WARM if i % 4 else STONE),
                    (4.21, 4.392, 0.767, LIME),
                ]:
                    g.beam(
                        location(a, 0, (y0 + y1) / 2),
                        location(b, 0, (y0 + y1) / 2),
                        w,
                        m,
                        0,
                        y1 - y0,
                        True,
                    )
                if side < 0 and j == 2:
                    A, B = a + 0.0015 / n, b - 0.0015 / n
                    g.quad(
                        location(A, 0.375, 1.062),
                        location(B, 0.375, 1.062),
                        location(B, 0.375, 2.88),
                        location(A, 0.375, 2.88),
                        LEAD if i % 5 == 1 else IRON,
                    )
                    if i == 0:

                        def label(x, z, y, n=n):
                            return location((0.5 - x / 3.35) / n, z, y)

                        inscription(
                            g, label, "1914   1918", 1.889, 0.425, 0.046, LIME, 53
                        )
                    else:
                        for r in range(8):
                            m = 0.34 + 0.36 * (0.5 + 0.5 * cos(i * 15 + r))
                            y = 1.285 + r * 0.19
                            g.quad(
                                location(a + 0.096 / n, 0.395, y),
                                location(a + (0.23 + m) / n, 0.395, y),
                                location(a + (0.23 + m) / n, 0.395, y + 0.021),
                                location(a + 0.096 / n, 0.395, y + 0.021),
                                GRAY,
                                41,
                            )
            for u in range(0, n, 4):
                q = location(u / n, 0, 0)
                g.box(
                    q[0] - 0.413,
                    q[1] - 0.413,
                    q[0] + 0.413,
                    q[1] + 0.413,
                    q[2] - 0.911,
                    q[2] + 4.42,
                    STONE,
                )
    return g


def terrain(patch):
    _, records = active()
    ground = []
    groves = {}
    for idx, (path, offset, kind, n, size, (x, _, z, u, _, w)) in records.items():
        if kind not in (0, 3) or x > 8120 or u < 7170 or z > 0 or w < -842:
            continue
        with path.open("rb") as f:
            f.seek(offset)
            raw = zlib.decompress(f.read(size))
        if kind == 0:
            ground.append(np.frombuffer(raw, VERTEX).reshape(n, 3))
        else:
            groves[idx] = np.frombuffer(raw, "<f4").reshape(n, 9)
    H = GroundQuery(ground)
    # Restore the planted strip to the north of the chapel. The old canopy
    # extraction mistook several pieces of its masonry for specimen trees.
    i = 51315
    trees = groves[i].copy()
    cp = (trees[:, [0, 2]] - CHAPEL) @ np.array([[0.465, 0.885], [0.885, -0.465]])
    move = (abs(cp[:, 1]) < 14) & (abs(cp[:, 0]) < 9)
    print("Chapel canopy corrections", move.sum())
    pts = world(CHAPEL, WEST)
    proposed = [(-11.45, t) for t in range(-14, 15, 4)] + [
        (-16, t) for t in range(-13, 15, 4)
    ]
    idx = 0
    for j in np.flatnonzero(move):
        while True:
            q = pts(proposed[idx])
            idx += 1
            if np.linalg.norm(trees[~move][:, [0, 2]] - q, axis=1).min() > 1.8:
                break
        trees[j, [0, 2]] = q
        trees[j, 1] = H.height(*q) - 0.18
        trees[j, 3] = min(1.02, trees[j, 3])
    name, n, b = patch.groves[i]
    assert name == "faubourg.ikh" and len(trees) == n
    patch.records[i] = (n, b, *encode(3, 0, trees))
    groves[i] = trees
    return H, np.concatenate(list(groves.values())), ground


def paving(H, ground):
    # Walkable paving and edge stones follow every underlying triangle.
    g = Mesh(lambda p: p)
    for line, start, end in [
        (0, 2.7, 116.8),
        (-5.46, 116.8, 180),
        (5.46, 116.8, 180),
        (0, 116.8, 202),
    ]:
        w = 2.61 if start < 5 else 1.65
        for shift, half, rise, m in [
            (0, w, 0.039, (36, (146, 143, 135))),
            (-w - 0.139, 0.143, 0.112, LIME),
            (w + 0.139, 0.143, 0.112, LIME),
        ]:
            x = line + shift
            plate = sh.Polygon(
                AXIS(
                    [
                        (x - half, -start),
                        (x + half, -start),
                        (x + half, -end),
                        (x - half, -end),
                    ]
                )
            )
            if abs(line) > 0 and shift != 0 and line * shift < 0:
                plate = sh.Polygon(
                    AXIS(
                        [
                            (x - half, -120.1),
                            (x + half, -120.1),
                            (x + half, -end),
                            (x - half, -end),
                        ]
                    )
                )
            for q in ground:
                pts = q["p"][:, :, [0, 2]].astype(float)
                if not sh.intersects(plate, sh.box(*pts.min((0, 1)), *pts.max((0, 1)))):
                    continue
                for tri in sh.polygons(pts):
                    if not sh.intersects(tri, plate):
                        continue
                    cut = sh.intersection(tri, plate)
                    if cut.area > 1e-4:
                        g.slab(cut, lambda x, z, rise=rise: H.height(x, z) + rise, m)
    # Paved forecourts and the two lawns flanking the stair at the
    # crematorium. Individual joints are carried by the paving material.
    for origin, a, b, c, d, mat in [
        (CRYPT, -30.6, 13.2, 30.6, 25.9, (36, (188, 178, 161))),
        (CRYPT, -29.4, 14.61, -6.8, 24.825, (31, (106, 131, 72), 22)),
        (CRYPT, 6.8, 14.61, 29.4, 24.825, (31, (106, 131, 72), 22)),
        # Both sets of steps open onto the same continuous apron. Cover
        # the generic asphalt and its edge stripes between the two staircases.
        (world(CHAPEL, WEST), -9.45, 7.45, 23.75, 20.86, (36, (169, 164, 154))),
    ]:
        plate = sh.Polygon(origin([(a, b), (c, b), (c, d), (a, d)]))
        for q in ground:
            pts = q["p"][:, :, [0, 2]].astype(float)
            if not sh.intersects(plate, sh.box(*pts.min((0, 1)), *pts.max((0, 1)))):
                continue
            for tri in sh.polygons(pts):
                if not sh.intersects(tri, plate):
                    continue
                cut = sh.intersection(tri, plate)
                if cut.area > 1e-4:
                    g.slab(
                        cut,
                        lambda x, z, mat=mat: (
                            H.height(x, z) + (0.128 if mat[0] == 31 else 0.051)
                        ),
                        mat,
                    )
        if mat[0] == 31:
            for j in range(3):
                for k in range(7):
                    x, z = origin((a + 2.09 + k * 3.052, b + 1.96 + j * 3.1))
                    y = H.height(x, z)
                    g.post(
                        (x, z),
                        0.531,
                        y - 0.131,
                        y + 0.481,
                        (31, (62, 99, 51), 23),
                        MID,
                        n=8,
                    )
                    for t in (0, 2.0, 4.0):
                        g.post(
                            (x + 0.231 * sin(t), z + 0.231 * cos(t)),
                            0.17,
                            y + 0.438,
                            y + 0.565,
                            (0, ((180, 77, 65), (236, 205, 141), (204, 133, 78))[j]),
                            CLOSE,
                            n=5,
                        )
    return g


def burial_ground(H, trees):
    data = json.loads(Path(__file__).with_name("plan.json").read_text())
    outline = sh.Polygon(data["boundary"])
    paths = sh.STRtree([sh.LineString(p) for p in data["paths"]])
    masonry = sh.STRtree(
        [sh.Polygon(p) for p in data["buildings"]]
        + [
            sh.Polygon(CRYPT([(-41, -46), (43, -46), (43, 36), (-41, 36)])),
            sh.Point(GATE).buffer(17),
            sh.Point(7486, -390).buffer(17),
            sh.Point(CHAPEL).buffer(17),
        ]
    )
    trunks = cKDTree(trees[:, [0, 2]])
    rng = np.random.default_rng(1804)
    packed = Mesh(lambda p: p)
    palette = [
        LIME,
        GRAY,
        STONE,
        RUST,
        WARM,
        SHADE,
        (21, (113, 119, 118)),
        (21, (210, 201, 187)),
    ]

    def row(u, v):
        return AXIS((u, -v))

    def location(c, ang):
        # Copy local corners into a common batch. One render packet per LOD
        # and sector, never one per tomb.
        dx, dz = np.cos(ang), np.sin(ang)

        def point(t):
            x, z, y = t
            return c[0] + x * dx - z * dz, c[1] + z * dx + x * dz, y

        return point

    def append(g, p):
        for lod, faces in g.batches.items():
            packed.batches[lod].extend(
                (tuple(p(t) for t in vs), *attrs) for vs, *attrs in faces
            )

    # Main promenade: small freestanding family chapels.
    count = 0
    for side in (-1, 1):
        for i in range(64):
            v = 16.8 + i * 2.98
            u = side * (8.61 if v < 110 else 11.68)
            c = row(u, v)
            pt = sh.Point(c)
            if (
                trunks.query(c)[0] < 1.96
                or len(paths.query(pt, predicate="dwithin", distance=2.82))
                or len(masonry.query(pt, predicate="dwithin", distance=2.4))
            ):
                continue
            if not outline.contains(pt):
                continue
            a = -0.484 + (pi if side > 0 else 0)
            p = location(c, a)
            y = H.height(*c)
            g = Mesh(None)
            r = rng.uniform(0.814, 1.128)
            m = palette[rng.integers(len(palette))]
            h = y + rng.uniform(2.51, 3.83)
            g.box(-r - 0.116, -1.34, r + 0.116, 1.47, y - 1.11, y + 0.347, GRAY)
            g.box(-r, -1.245, r, 1.215, y + 0.347, h, m)
            g.box(-r - 0.106, -1.35, r + 0.106, 1.31, h, h + 0.192, LIME)
            if i % 4 != 3:
                gable(
                    g,
                    0,
                    0,
                    r + 0.11,
                    1.353,
                    h + 0.192,
                    0.573,
                    m,
                    SLATE if i % 3 else GRAY,
                )
                if i % 3 != 2:
                    cross(g, 0, 1.201, h + 0.728, 0.567, IRON if i % 2 else LIME)
            else:
                g.box(-r + 0.142, -1.08, r - 0.142, 1.03, h + 0.192, h + 0.417, WARM)
            facade(g, 0, 1.232, y + 0.37, 1.09, h - y - 0.67, LEAD if i % 2 else DOOR)
            if i % 3:
                arch(g, 0, 1.251, h - 0.59, 0.479, 0.48, DOOR, 8, pi, CLOSE)
                arch(g, 0, 1.272, h - 0.59, 0.603, 0.121, LIME, 8, pi, CLOSE)
            else:
                facade(g, 0, 1.262, h - 0.386, 1.32, 0.19, STONE, CLOSE)
            for k in (-1, 1):
                g.box(
                    k * 0.672 - 0.086,
                    1.172,
                    k * 0.672 + 0.086,
                    1.348,
                    y + 0.316,
                    h - 0.24,
                    STONE,
                    CLOSE,
                )
                for ox in (0.118, 0.322):
                    g.beam(
                        (k * ox, 1.266, y + 0.401),
                        (k * ox, 1.266, h - 0.62),
                        0.041,
                        IRON,
                        CLOSE,
                    )
            append(g, p)
            count += 1
    print("Family chapels", count)
    # Rows of lower vaults and stelae. Retain the winding footpaths.
    centers = []
    for u in np.arange(-428, 482, 6.17):
        if abs(u) < 16:
            continue
        for v in np.arange(-98, 850, 6.41):
            if rng.random() > 0.794:
                continue
            centers.append(
                row(u + rng.uniform(-0.72, 0.72), v + rng.uniform(-0.81, 0.81))
            )
    centers = np.array(centers)
    core = outline.buffer(-4.4)
    candidates = centers[
        sh.contains_xy(core, *centers.T) & (trunks.query(centers)[0] > 1.69)
    ]
    keep = np.ones(len(candidates), bool)
    points = sh.points(candidates)
    for index, margin in ((paths, 3.011), (masonry, 2.75)):
        keep[index.query(points, predicate="dwithin", distance=margin)[0]] = False
    print("Vaults", int(keep.sum()))
    for c in candidates[keep]:
        y = H.height(*c)
        assert y > 15
        p = location(c, rng.choice([-0.484, 1.087, 0.135, -0.484]))
        g = Mesh(None)
        r = rng.uniform(0.565, 0.88)
        h = y + rng.uniform(0.351, 0.679)
        m = palette[rng.integers(len(palette))]
        g.box(
            -r, -1.22, r, 1.22, y - 1.64, h, m, cap=GRAY if rng.random() < 0.25 else m
        )
        t = rng.random()
        if t < 0.69:
            g.box(
                -r * 0.871,
                -1.15,
                r * 0.871,
                -0.881,
                h,
                h + rng.uniform(0.613, 1.671),
                m,
            )
        elif t < 0.815:
            g.box(
                -r + 0.061,
                -1.178,
                r - 0.061,
                1.138,
                h,
                h + rng.uniform(1.486, 2.024),
                m,
                cap=SLATE,
            )
        elif t < 0.954:
            cross(g, 0, -0.863, h, 1.367, STONE)
        append(g, p)
    return packed


def build():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    patch = Overlay(ROOT, names[: names.index("reuilly.ikh") + 1])
    H, trees, q = terrain(patch)
    mausoleum = thiers()
    assert len(patch.building(50906)) == 115
    patch.rebuild_structure(50906, next(mausoleum.emit())[2])
    del mausoleum.batches[0]
    for i, j, n in [(50946, 0, 73)]:
        old = patch.building(i)
        chosen = components(old) == j
        assert chosen.sum() == n
        patch.rebuild_structure(i, old[~chosen])
    body = crematorium()
    assert len(patch.building(50927)) == 657
    patch.rebuild_structure(50927, next(body.emit())[2])
    del body.batches[0]
    for site in [
        portal(),
        chapelle(),
        mausoleum,
        memorial(H),
        body,
        cloister(),
        paving(H, q),
        burial_ground(H, trees),
    ]:
        patch.add(site)
    return patch


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--output", type=Path, default=ROOT / "lachaise.ikh")
    args = parser.parse_args()
    patch = build()
    path = args.output
    if args.check:
        check(patch, path)
    else:
        patch.save(path)
