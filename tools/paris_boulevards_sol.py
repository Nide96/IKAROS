"""One continuous terrain mesh for the three covered passages, including the ten risers."""

import numpy as np
import shapely as sh


def footprint(f, margin):
    start = f.start - margin
    end = f.end + margin
    if f.index == 1:
        end += 1.86
    if f.index in (2, 4):
        end += 1.65
    if f.index in (2, 3, 5):
        start -= 1.7
    return start, end, f.width + margin


class Flooring:
    def __init__(self, arcs):
        self.arcs = arcs
        outlines, lines = [], []
        for f in arcs:
            a, b, w = footprint(f, 0.12)

            def path(v, low=a, high=b):
                return list(f.world([(u, v) for u in (low, *f.us[1:-1], high)]))

            f.inner = sh.Polygon(path(-w) + path(w)[::-1])
            outlines.append(f.inner)
            lines.append(f.inner.boundary)
            for sign in (-1, 1):
                for v in (1.04, 1.10, 1.31, 1.36):
                    lines.append(sh.LineString(path(sign * v)))

            def cross(u, side=w):
                return sh.LineString(f.world([(u, -side), (u, side)]))

            # Force landings and threshold levels onto the shared triangle mesh.
            for u in (
                f.start,
                f.start + 1.0,
                f.start + 2.0,
                f.end - 2.0,
                f.end - 1.0,
                f.end,
            ):
                lines.append(cross(u))
            if f.index == 2:
                # The last 8 mm under each nosing are the face of the riser.
                # This keeps ground queries and the swept collision mesh identical.
                for u in 3.35 + np.arange(10) * 0.36:
                    for offset in (-0.048, 0.0, 0.008, 0.053):
                        lines.append(cross(u + offset, 1.59))
            elif f.index in (1, 3):
                # Alternating diamond inlays, inset as part of the ground, never decals.
                for u in np.arange(2.8, b - 2.8, 0.72):
                    for v in (-0.72, 0.0, 0.72):
                        r = 0.335
                        lines.append(
                            sh.Polygon(
                                f.world(
                                    [(u + r, v), (u, v + r), (u - r, v), (u, v - r)]
                                )
                            ).boundary
                        )
            elif f.index == 0:
                lines.append(cross(f.us[1]))
                for u in np.arange(2.0, b - 1, 1.28):
                    lines.append(cross(u))
            elif f.index == 4:
                for u in np.arange(1.7, b - 2.0, 3.08):
                    for off in (0, 0.075, 0.18, 0.255):
                        lines.append(cross(u + off))
        self.walk = sh.union_all(outlines)
        self.extent = self.walk.buffer(0.45, join_style="mitre")
        self.edges = sh.union_all([self.extent.boundary, *lines])

    def profile(self, coords, initial):
        points = sh.points(coords)
        dist = sh.distance(points, self.walk)
        inside = dist < 0.44999
        at = coords[inside]
        # Nearest axis with endpoints clamped to the landings. No smoothing
        # through walls from one of the parallel Jouffroy halls to the other.
        distances, heights = [], []
        for f in self.arcs:
            u, v = f.local(at).T
            clipped = np.clip(u, 0, f.length)
            distances.append(v * v + (u - clipped) ** 2)
            y = f.floor(clipped)
            if f.index == 2:
                k = np.clip((u - 3.35) / 0.36, 0.0, 10.0)
                n = np.floor(k + 1.0e-7)
                y = f.low - 0.165 * (n + np.clip((k - n) * 45.0, 0, 1))
            heights.append(y)
        y = np.take_along_axis(
            np.array(heights), np.argmin(distances, axis=0)[None], axis=0
        )[0]
        initial[inside] += (y - initial[inside]) * (1 - dist[inside] / 0.45)
        return initial

    def label(self, coords, mesh):
        for f in self.arcs:
            sel = sh.contains_xy(f.inner, *coords.mean(1).T)
            uv = f.local(coords[sel])
            u, v = uv.mean(1).T
            v = abs(v)
            dark = ((v > 1.04) & (v < 1.10)) | ((v > 1.31) & (v < 1.36))
            cream = np.tile([223, 211, 187], (len(u), 1))
            ink = (109, 76, 58)
            if f.index in (1, 3):
                du = abs((u - 2.8 + 0.36) % 0.72 - 0.36)
                dark |= (
                    (du + np.minimum(v, abs(v - 0.72)) < 0.335)
                    & (u > 2.46)
                    & (u < footprint(f, 0.12)[1] - 2.46)
                )
                ink = (65, 61, 62)
            elif f.index == 0:
                cream -= (np.floor((u - 2) / 1.28).astype(int) % 2)[:, None] * 9
            elif f.index == 2:
                pos = (u - 3.35) % 0.36
                dark = (u > 3.35 - 0.048) & (u < 6.65) & ((pos > 0.312) | (pos < 0.053))
                cream[:] = (172, 166, 154)
                ink = (78, 75, 72)
            elif f.index == 4:
                pos = (u - 1.7) % 3.08
                dark |= (
                    ((pos < 0.075) | ((pos > 0.18) & (pos < 0.255)))
                    & (u > 1.7)
                    & (u < f.length - 1)
                )
            mesh["id"][sel] = 0
            mesh["tag"][sel] = 0
            mesh["rgb"][sel] = np.where(dark[:, None], ink, cream)[:, None, :]
            mesh["uv"][sel] = uv
