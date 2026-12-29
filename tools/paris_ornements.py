"""Cook closed, street-scale reliefs in the wall frame of parisWall.

Input is one pair of adjacent IKS3 wall triangles and a registered elevation.
Neither the survey nor the procedural windows are rewritten. Dimensions are m.
"""

import numpy as np
from paris_architecture import BOX, FINE, IRON, STREET, Geometry, frame, unit

# Closed vertical prism. Two eight-triangle bevels flank each stone opening.
# One-sided strips would expose their backs in an oblique FPV pass.
RIDGE = np.array(
    [
        [-0.5, -0.5, -0.5],
        [0.5, -0.5, -0.5],
        [0, -0.5, 0.5],
        [-0.5, 0.5, -0.5],
        [0.5, 0.5, -0.5],
        [0, 0.5, 0.5],
    ]
)[
    [
        [0, 1, 2],
        [3, 5, 4],
        [0, 3, 4],
        [4, 1, 0],
        [1, 4, 5],
        [5, 2, 1],
        [2, 5, 3],
        [3, 0, 2],
    ]
]
PAINT = ((223, 219, 205), (116, 135, 125), (108, 121, 127), (193, 184, 164))
ALUMINIUM = (
    ((142, 144, 143), (184, 184, 178), (100, 109, 111)),  # neutral
    ((138, 128, 113), (177, 165, 143), (117, 106, 94)),  # anodised bronze
    ((113, 127, 137), (153, 167, 176), (90, 106, 118)),  # blue-grey
)


def _batch(g, at, size, material, reach=STREET, shape=BOX):
    """Emit a whole family of members, e.g. every sill, in one NumPy batch."""
    centres = np.stack(np.broadcast_arrays(*at), -1).reshape(-1, 1, 1, 3)
    faces = centres + shape * size
    g.add(faces, material, reach)
    return faces


def _palette(tint, style, seed):
    # Keep the existing variation across party walls. Never roll colours
    # per floor: dressed stone comes from the same quarry on one elevation.
    base = tint.astype(float)
    if style in (4, 5, 6):
        return tuple((0, colour) for colour in ALUMINIUM[style - 4])
    if style in (3, 8):
        base = 0.55 * base + 0.45 * np.array([221, 193, 160])
    base = np.clip(0.65 * base + [76, 71, 63] + seed % 9 - 4, 118, 231)
    stone = (8, tuple(np.rint(base).astype(int)))
    lip = (8, tuple(np.rint(np.minimum(base + [17, 18, 19], 245)).astype(int)))
    return stone, lip, (0, PAINT[(seed // 11) % len(PAINT)])


def _opening(wall, style):
    # Same dimensions and wall seed as parisWall in paris_render.hpp.
    if style == 2:
        return 0.197, 0.308
    if style in (3, 8):
        return 0.221, 0.302
    if style in (4, 5):
        return 0.315, 0.272
    if style == 6:
        return 0.385, 0.353
    tag = np.floor(wall["rgb"][0, :2].astype(float) * (127.0 / 255.0))
    n = unit(wall["n"][0].astype(float))
    tag += np.floor(n[[0, 2]] * 4 + 0.001)
    block = (52.982 * ((tag @ [0.06711, 0.005837]) % 1.0)) % 1.0
    return 0.204 + 0.028 * block, 0.339


def _crown(g, width, left, right, room, projection, stone, lip, modillions):
    # Slope the coping, not the window grid. Thin the courses where the
    # lower end of the eaves comes close to a top-floor lintel.
    height = min(0.265, room - 0.015)
    if height < 0.045:
        return
    for low, high, depth, inset, material in (
        (0.96, 0.30, projection * 0.73, 0.095, stone),
        (0.34, 0.0, projection, 0.067, lip),
    ):
        faces = _batch(
            g,
            (width / 2, right - 0.009 - (low + high) * height / 2, depth / 2 - 0.01),
            (width - 2 * inset, height * (low - high), depth),
            material,
        )
        faces[..., 1] += (left - right) * (1 - faces[..., 0] / width)
    if modillions and room > 0.396:
        # A row of tapered brackets immediately below the Haussmann coping.
        # Keep at least 2 cm of air above the upper lintels. Their faces
        # recede from the overhanging stone by another 2 cm at the top.
        x = (np.arange(modillions) + 0.5) * (width / modillions)
        depth = projection * 0.73 - 0.022
        brackets = _batch(
            g, (x, right - 0.305, depth / 2 - 0.012), (0.157, 0.139, depth), lip, FINE
        )
        brackets[..., 1] += (left - right) * (1 - brackets[..., 0] / width)
        brackets[..., 2] -= 0.052 * ((BOX[..., 1] < 0) & (BOX[..., 2] > 0))


def _guard(g, x, mid, half, rise, h, pitch, bow):
    # One row between the two possible IKS3 balconies. The handrail curves
    # back into the jambs. Six pickets register to the painted grille.
    radius = half + pitch * 0.017
    rail = mid - h * 0.159
    foot = mid - rise + 0.002
    nodes = np.linspace(-radius, radius, 5)
    depths = 0.038 + bow * (1 - (nodes / radius) ** 2)
    for k in range(4):
        u = (nodes[k] + nodes[k + 1]) / 2
        w = radius * 0.5 + 0.004
        shape = BOX * (w, 0.021 * h + 0.004 * (k % 2), 0.035)
        shape[..., 2] += BOX[..., 0] * (depths[k + 1] - depths[k])
        _batch(g, (x + u, rail, (depths[k] + depths[k + 1]) / 2), 1, IRON, FINE, shape)
    u = np.array([-5, -3, -1, 1, 3, 5]) * (pitch / 26)
    z = np.interp(u, nodes, depths)
    _batch(
        g,
        (x[:, None] + u, (foot + rail) / 2, z),
        (0.034, rail - foot, 0.032),
        IRON,
        FINE,
        RIDGE,
    )


def build(pair, spec, *, straight_rails=True):
    """Return {STREET: [triangles], FINE: [triangles]} for one wall pair."""
    t, other = pair
    style, seed = int(spec["style"]), int(spec["seed"])
    bays, floors, first = (int(spec[k]) for k in ("bays", "floors", "first"))
    a, b, c = t["p"].astype(float)
    d = other["p"][2].astype(float)
    uv = t["uv"].astype(float)
    width = np.linalg.norm(b - a)
    if not (
        0 <= style <= 8
        and bays > 0
        and 1 <= first < floors
        and width > 0
        and a[1] == b[1] < c[1]
        and d[1] > a[1]
        and np.array_equal(a[[0, 2]], d[[0, 2]])
        and np.array_equal(b[[0, 2]], c[[0, 2]])
        and (t["id"] == 15).all()
        and (t["tag"] & 15 == style).all()
        and uv[0, 0] == 0
        and uv[1, 0] == bays
        and uv[0, 1] <= first
        and uv[2, 1] > uv[0, 1]
    ):
        raise ValueError(f"Unregistered IKS3 elevation {spec['id']}")
    h = (c[1] - a[1]) / (uv[2, 1] - uv[0, 1])
    y0 = a[1] - h * uv[0, 1]
    pitch = width / bays
    n = unit(np.cross(b - a, c - a))
    g = Geometry([a[0], y0, a[2]], frame(n))
    modern = style in (4, 5, 6)
    stone, lip, wood = _palette(t["rgb"][0], style, seed)
    sx, sy = _opening(t, style)
    half, rise = sx * pitch, sy * h
    # The nearest edge of a possible shutter is .038 pitches from the glass.
    jamb = pitch * (0.025 if modern else 0.033)
    span = 2 * (half + jamb)
    axes = pitch * (np.arange(bays) + 0.5)
    levels = np.arange(first, floors)
    x, mid = np.meshgrid(axes, (levels + 0.5) * h)
    left, right = d[1] - y0, c[1] - y0
    # Do not place part of a frame above a clipped or raking wall.
    local_top = right + (left - right) * (1 - x / width)
    local_top -= abs(left - right) * (span / 2 + 0.08) / width
    head = 0.087 if modern else 0.127
    fits = mid + rise + head + 0.015 < local_top
    if not fits.any():
        raise ValueError(f"No complete bay below roof {spec['id']}")
    x, mid = x[fits], mid[fits]
    room = min(left, right) - (mid.max() + rise + head)
    _crown(
        g,
        width,
        left,
        right,
        room,
        0.167 if modern else 0.231 + seed % 5 * 0.014,
        stone,
        lip,
        bays * (2 + seed % 2) if style == 1 else 0,
    )
    # Reserve rows 2 and the attic for the pre-existing balcony slabs.
    inner = levels[(levels > 2) & (levels < floors - 1)]
    if len(inner):
        lines = inner if modern else inner[(seed // 7) % min(2, len(inner)) :: 2]
        _batch(
            g,
            (width / 2, (lines + 0.034) * h, 0.051),
            (width - 0.179, 0.042 * h, 0.128),
            lip,
        )

    # The bevel, sill and lintel stay visible at street range. The sash,
    # ironwork and cut stones use the shorter range on the same elevation.
    for sign in (-1, 1):
        _batch(
            g,
            (x + sign * (half + jamb / 2 + 0.002), mid, 0.029),
            (jamb, 2 * rise + 0.008, 0.076),
            stone,
            shape=BOX if modern else RIDGE,
        )
    _batch(
        g, (x, mid + rise + head / 2 - 0.003, 0.047), (span + 0.042, head, 0.117), stone
    )
    sill_depth = 0.121 if modern else 0.182
    sills = _batch(
        g,
        (x, mid - rise - 0.044, sill_depth / 2 - 0.012),
        (span + 0.075, 0.101, sill_depth),
        lip,
    )
    if not modern:
        # Undercut the projecting edge to catch a line of shade.
        sills[..., 2] -= 0.046 * ((BOX[..., 1] < 0) & (BOX[..., 2] > 0))
    _batch(g, (x, mid, 0.026), (0.024 * pitch, 2 * rise - 0.004, 0.076), wood, FINE)
    _batch(
        g, (x, mid + 0.127 * h, 0.034), (2 * half + 0.017, 0.022 * h, 0.091), wood, FINE
    )
    if not modern:
        principal = first + (seed // 5 % min(2, floors - first))
        select = mid == (principal + 0.5) * h
        if style in (0, 1, 7, 8) and select.any():
            u, h0 = x[select], mid[select] + rise
            _batch(g, (u, h0 + 0.145, 0.081), (span + 0.14, 0.056, 0.19), lip)
            keys = _batch(g, (u, h0 + 0.106, 0.097), (0.225, 0.184, 0.22), stone, FINE)
            keys[..., 0] -= BOX[..., 0] * (BOX[..., 1] < 0) * 0.102
        if len(inner):
            level = inner[(seed // 19) % len(inner)]
            _guard(
                g,
                axes,
                (level + 0.5) * h,
                half,
                rise,
                h,
                pitch,
                0.06 + 0.011 * (seed % 4),
            )

        if straight_rails:
            # The shader paints a rail across every traditional window at
            # -.159 in storey UV. Cover the projecting mullion in front of it,
            # except where the curved guard already occupies that row.
            plain = mid != (level + 0.5) * h if len(inner) else np.ones_like(mid, dtype=bool)
            if plain.any():
                # Turn the closed prism horizontally, flat face out. The rear
                # edge enters both jambs and the face clears the sash by 23 mm.
                _batch(
                    g,
                    (x[plain], mid[plain] - 0.159 * h, 0.061),
                    (2 * (half + 0.017 * pitch), 0.028 * h, 0.052),
                    IRON,
                    FINE,
                    RIDGE[..., [1, 0, 2]] * (1, 1, -1),
                )

    result = {}
    g.emit(result)
    if sum(len(group[0]) for group in result.values()) > 5500:
        raise ValueError(f"Triangle budget exceeded on elevation {spec['id']}")
    return result


def _check(pair, spec):
    """Check packed world-space vertices, not the pre-quantisation blocks."""
    a, b, c = pair[0]["p"].astype(float)
    uv = pair[0]["uv"].astype(float)
    h = (c[1] - a[1]) / (uv[2, 1] - uv[0, 1])
    width = np.linalg.norm(b - a)
    basis = frame(unit(np.cross(b - a, c - a)))
    groups = build(pair, spec)
    repeat = build(pair, spec)
    count = 0
    for reach in (STREET, FINE):
        (mesh,) = groups[reach]
        if mesh.tobytes() != repeat[reach][0].tobytes():
            raise ValueError(f"Unstable geometry at {spec}")
        p = mesh["p"].astype(float)
        x, y, z = ((p - a) @ basis.T).transpose(2, 0, 1)
        roof = c[1] - a[1] + (pair[1]["p"][2, 1] - c[1]) * (1 - x / width)
        if not (
            0 < x.min() <= x.max() < width
            and z.min() > -0.02
            and z.max() < 0.30
            and y.min() > (spec["first"] - uv[0, 1]) * h
            and (y < roof).all()
        ):
            raise ValueError(f"Elevation or shop boundary crossed at {spec}")
        # Each directed edge must occur once, with exactly one reverse.
        points, ids = np.unique(p.reshape(-1, 3), axis=0, return_inverse=True)
        u = ids.reshape(-1, 3)
        v = np.roll(u, -1, axis=1)
        edges = np.unique(u * len(points) + v)
        if len(edges) != u.size or not np.array_equal(
            edges, np.sort((v * len(points) + u).ravel())
        ):
            raise ValueError(f"Open or duplicate edge at {spec}")
        count += len(mesh)
    return count


def self_test():
    """CPU only. Sample eight real IKS3 elevations per style without writing files."""
    from paris_architecture import ROOT, survey

    samples = [0] * 9
    counts = []
    for mesh in survey(ROOT):
        p, uv = mesh["p"], mesh["uv"]
        lower = (mesh["id"][:, 0] == 15) & (p[:, 0, 1] == p[:, 1, 1])
        for i in np.flatnonzero(lower[:-1]):
            style = int(mesh["tag"][i, 0]) & 15
            if style > 8 or samples[style] >= 8:
                continue
            bays, floors = map(float, uv[i, 2])
            start = float(uv[i, 0, 1])
            if not (
                3 <= bays <= 7
                and 5 <= floors <= 7
                and start <= 2
                and bays.is_integer()
                and floors.is_integer()
            ):
                continue
            a, b, c = p[i].astype(float)
            pair = mesh[i : i + 2]
            if not (
                np.array_equal(p[i, [0, 2]], p[i + 1, :2])
                and abs(p[i + 1, 2, 1] - c[1]) <= 0.35
                and 2.6 <= (c[1] - a[1]) / (floors - start) <= 4.1
                and 2.65 <= np.linalg.norm(b - a) / bays <= 3.8
            ):
                continue
            spec = {
                "id": len(counts),
                "seed": 7919 * len(counts),
                "style": style,
                "bays": int(bays),
                "floors": int(floors),
                "first": 2,
            }
            counts.append(_check(pair, spec))
            samples[style] += 1
        if min(samples) == 8:
            break
    if min(samples) < 8:
        raise ValueError(f"Incomplete IKS3 coverage by style {samples}")
    print(
        f"CPU, {len(counts)} wall pairs, 9 styles, {np.mean(counts):.1f} triangles mean, {max(counts)} max"
    )


if __name__ == "__main__":
    self_test()
