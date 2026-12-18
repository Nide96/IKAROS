"""Refit the Pont Neuf to the quays and open the crossing on Île de la Cité."""

import json

import numpy as np
from paris_fetch import DATA
from paris_models import local


def _smooth(x):
    t = np.clip(x, 0, 1)
    return t * t * (3 - 2 * t)


def _line(spec):
    a, b, c, d = (local(*p) for p in spec["centerline"])
    return a, b, c, d, (d - a) / np.linalg.norm(d - a)


def level(ground, offset):
    """Match only the apron and junction. Leave both lower towpaths intact."""
    spec = json.loads((DATA / "paris-pont-neuf.json").read_bytes())
    a, _, _, d, u = _line(spec)
    x, z = np.floor(np.minimum(a, d) + offset).astype(int) - 36
    i, j = np.ceil(np.maximum(a, d) + offset).astype(int) + 36
    patch = ground[z:j, x:i]
    dz, dx = np.mgrid[z:j, x:i] - (offset + a)[::-1, None, None] + 0.5
    s = dx * u[0] + dz * u[1]
    q = dz * u[0] - dx * u[1]
    for lo, hi, center, height in [
        (-3, 3, 0, 9.46),
        (81, 127, 1.65, 10.27),
        (272, 279, 0, 9.1),
    ]:
        weight = _smooth((19 - abs(q - center)) / 7)
        weight *= _smooth((s - lo + 6) / 6) * _smooth((hi + 6 - s) / 6)
        patch += weight * (height - patch)


def fit(material, t, spec):
    a, b, c, d, u = _line(spec)
    points = t[:, :, [0, 2]]
    s = (points - a) @ u
    y = t[:, :, 1]
    # The published GLB has 18 m smoothstep ramps down to a zero datum.
    # Measure along the individual approach vectors to retain the camber.
    margin = np.minimum(
        (points - a) @ ((b - a) / np.linalg.norm(b - a)),
        (points - d) @ ((c - d) / np.linalg.norm(c - d)),
    )
    lift = np.interp(
        s,
        [0, 22, 46, 80, 128, 172, 253, 275],
        [1.71, 1.1, 1.1, 2.44, 2.44, 1.1, 1.1, 1.35],
    )
    keep = np.ones(len(t), dtype=bool)
    if material in ("stone", "rail", "trim"):
        # Remove the parapets, corbels and their lights as complete sections
        # while retaining the arch barrels and the full-width deck.
        # Two triangles per face share the same end station in both LODs.
        # Testing their centroids would leave half a wall at the junction.
        end = s.max(1)
        crossing = (end > 79) & (end < 131)
        keep &= ~(crossing & (y.max(1) > 7.65))
    y += spec["deckHeightM"] * (1 - _smooth((margin + 0.055) / 18))
    y += lift * _smooth((y + 1) / 2)
    y[(margin > 18) & (y < 0.85)] -= 1.5
    return t[keep]
