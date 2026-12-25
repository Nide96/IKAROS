"""Rebuild the two Louvre crossings and meet the existing Carrousel ground.

Authoring only. Uses the same registered Louvre GLBs, terrain and Embree
visibility as paris_pack.py. Other landmark cells, the atlas and the sky
are copied without resampling. Build this district after champs.ikh.
"""

import argparse
import gzip
import json
import re
import struct
from pathlib import Path

import numpy as np
import paris_louvre
import paris_monuments as pm
import paris_pack as pp
from paris_guichets_sol import local, pave
from paris_halles import Overlay, nearby
from paris_halles_mesh import FAR

INDEX = pm.NAMES.index("paris-louvre")


def resident(source, out, frame):
    records = json.loads((source / "monuments.json").read_text())
    site = records[INDEX]
    bounds = np.array(site["bounds_xzwh_m"], "f4")
    data = memoryview(gzip.decompress((source / "seine.ikp").read_bytes()))
    magic, n, count = struct.unpack_from("<4sII", data)
    if magic != b"IKP2" or n != 33 or site["name"] != pm.NAMES[INDEX]:
        raise ValueError("Unexpected IKP2 index")
    head = 12 + 16 * n
    blocks = np.frombuffer(data, "<u4", n * 4, 12).reshape(n, 4).copy()
    end = head + 24 * (count + int(blocks[:, 0].sum()))
    if blocks[:, 3].sum() != count or len(data) != end + 2048 * 512 * 3:
        raise ValueError("Invalid IKP2 data")
    ground = np.clip(pp.raster("MNT") - pp.DATUM, 0.92, 135)
    pp.level_landmarks(ground)
    survey = pm.prepare()
    payload = []
    offset = head
    for lod, column, prefix in (("near", 3, 6426), ("far", 0, 1818)):
        near = lod == "near"
        start = head + 24 * (int(blocks[:INDEX, column].sum()) + (0 if near else count))
        length = int(blocks[INDEX, column])
        orig = np.frombuffer(data, pp.vertex, length, start)
        if length != 3 * site[lod] or not (orig["params"] % n == INDEX + 1).all():
            raise ValueError("Unexpected Louvre cell")
        v = pp.fitted(site["name"], lod, ground)
        extra = pm.ornament(
            INDEX, frame, pp.mesh, (pm.METAL, pm.GOLD, pm.CARVED, pm.DETAIL), near
        )
        if extra is not None:
            v = np.concatenate((v, extra))
        pm.register(INDEX, v)
        v = paris_louvre.refine(v, near, pp.mesh, frame)
        if not np.array_equal(v["pos"][:prefix], orig["pos"][:prefix]):
            raise ValueError("Pei pyramid or clock registration changed")
        pm.shade(INDEX, v, pm.project(survey, v, bounds)[1], bounds)
        v[:prefix] = orig[:prefix]  # Retain exact pyramid and dial bytes.
        uv = v["uv"][v["params"] == pm.AERIAL * n + INDEX + 1]
        if (uv < 0).any() or (uv > 1).any():
            raise ValueError("Roof projection outside the original atlas")
        payload += [data[offset:start], v.tobytes()]
        offset = start + length * 24
        blocks[INDEX, (slice(1, 4) if near else 0)] = len(v)
        site[lod] = len(v) // 3
        print("Louvre", lod, length // 3, "->", site[lod], "triangles")
    tmp = out / "seine.ikp.tmp"
    with (
        tmp.open("wb") as file,
        gzip.GzipFile("seine.ikp", "wb", compresslevel=5, fileobj=file, mtime=0) as f,
    ):
        f.write(struct.pack("<4sII", magic, n, int(blocks[:, 3].sum())))
        f.write(blocks.tobytes())
        for part in payload:
            f.write(part)
        f.write(data[offset:])
    tmp.replace(out / "seine.ikp")
    (out / "monuments.json").write_text(
        json.dumps(records, ensure_ascii=False, indent=2) + "\n"
    )


def trim(mesh, local_s):
    # Clip only the overhang of the existing western wing. Some of these
    # triangles run along 200+ m of Rivoli. Preserve UVs along the seam.
    out = []
    for face, coords in zip(mesh, local_s, strict=True):
        polygon = []
        for i in range(3):
            a, b = face[i - 1], face[i]
            u, v = coords[i - 1] + 146.0, coords[i] + 146.0
            if u * v < 0:
                vertex = a.copy()
                for attr in ("p", "uv"):
                    vertex[attr] = (
                        u * b[attr].astype(float) - v * a[attr].astype(float)
                    ) / (u - v)
                polygon.append(vertex)
            if v <= 0:
                polygon.append(b)
        for k in range(2, len(polygon)):
            out.append((polygon[0], polygon[k - 1], polygon[k]))
    return np.array([list(r) for r in out], dtype=mesh.dtype).reshape(-1, 3)


def clear_wings(source, patch):
    expected = {15003, 15054, 15055, 20424, 24010, 27595, 31180}
    removed = 0
    for index, layer, detail, size, _, mesh in nearby(source, (2970, -715, 3425, -245)):
        if index in expected:
            s, t = local(mesh["p"][:, :, ::2]).transpose(2, 0, 1)
            select = (
                (s.max(1) > -146)
                & (s.min(1) < -86.74)
                & (t.max(1) > -162)
                & (t.min(1) < -118)
            )
            if (
                not select.any()
                or (s[select] > -86.74).any()
                or (t[select] > -118).any()
            ):
                raise ValueError("West wing no longer matches the cut")
            keep = trim(mesh[select], s[select])
            new = np.concatenate((mesh[~select], keep))
            expected.remove(index)
        elif layer == 3:
            # Remove false tree detections rooted inside the stone wings.
            s, t = local(mesh[:, :3:2]).T
            select = (
                ((s > -255) & (s < -186) & (t > 110) & (t < 143))
                | ((s >= -186) & (s < -79) & (t > 126) & (t < 143))
                | ((s >= -79) & (s < 68) & (t > 126.14) & (t < 140))
                | ((s >= -146) & (s < -86.74) & (t > -149) & (t < -129))
                | ((s >= -86.74) & (s < -10.44) & (t > -144.12) & (t < -117.3))
            )
            if not select.any():
                continue
            new = mesh[~select]
            removed += select.sum()
        else:
            continue
        patch.replace(index, len(mesh), size, layer, detail, new)
    if expected:
        raise ValueError("Missing original Louvre wing")
    print("Trees inside buildings removed:", removed)


def reconstruct(source, out):
    out.mkdir(parents=True, exist_ok=True)
    spec = (Path(__file__).resolve().parents[1] / "src/metro.hpp").read_text()
    order = re.findall(
        r'"([\w-]+\.ikh)"', spec.split("districtFiles", 1)[1].split("};", 1)[0]
    )
    patch = Overlay(source, order[: order.index("guichets.ikh")])
    frame = pm.frame(pm.NAMES[INDEX])
    clear_wings(source, patch)
    pave(source, patch)
    for g in paris_louvre.gates(frame):
        del g.batches[FAR]  # The identical structural batch already lives in IKP2.
        patch.add(g)
    resident(source, out, frame)
    patch.save(out / "guichets.ikh")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=pp.OUT)
    cli.add_argument("--out", type=Path, default=pp.OUT)
    cfg = cli.parse_args()
    reconstruct(cfg.source, cfg.out)
