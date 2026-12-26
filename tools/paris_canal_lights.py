"""Re-anchor the two lights crossing passerelle Arletty. Preserve winter pairs."""

import argparse
import hashlib
import json
import struct
import zlib
from pathlib import Path

import numpy as np
from paris_beaubourg_frame import Frame
from paris_canal_detail import AXIS, RADIUS, deck
from paris_halles import ROOT

LIGHTS = "68e6a0798ba49acc7ac4d8de6b6918a4d70f193a4260714c0cb5e4b75f9a018a"
WINTER = "f5087ca90c1352d55d7c4e5d0efeaf89eaa328c84f85db15d3d12d24f4f3f2bd"
FIXTURES = (7719, 20231)


def ordered(points):
    return np.lexsort((points[:, 1], points[:, 2], points[:, 0]))


def realign(source, out):
    raw = (source / "lamps.ikl").read_bytes()
    winter = (source / "hiver.ikx").read_bytes()
    if out.resolve() == source.resolve():
        raise ValueError("Choose a separate output directory")
    if (
        hashlib.sha256(raw).hexdigest() == "1085d8e072dedf6a503543a865f6feb172c4c476b7d19ed7fa7d99c5d2fd6335"
        and hashlib.sha256(winter).hexdigest() == "b1720632445a83f40915a9fd5624834d8905c0554ee42642f0bc68c744df1fbf"
    ):
        out.mkdir(exist_ok=True, parents=True)
        (out / "lamps.ikl").write_bytes(raw)
        (out / "hiver.ikx").write_bytes(winter)
        return
    if (
        hashlib.sha256(raw).hexdigest() != LIGHTS
        or hashlib.sha256(winter).hexdigest() != WINTER
    ):
        raise ValueError(
            "Expected inventories immediately after the Paris bridge correction"
        )
    magic, n = struct.unpack_from("<4sI", raw)
    points = np.frombuffer(raw, "<f4", offset=8).reshape(-1, 3)
    old = ordered(points)
    pairs = np.frombuffer(winter, "<u4", offset=12).reshape(-1, 2)
    if (
        magic != b"IKL1"
        or n != len(points)
        or struct.unpack_from("<4sII", winter)
        != (b"IKX1", zlib.crc32(points[old]), len(pairs))
    ):
        raise ValueError("Invalid fixtures or anchors")
    if not np.allclose(
        points[list(FIXTURES)],
        [[5429.986, 14.201462, -1767.6362], [5450.5728, 13.099446, -1777.9707]],
        rtol=0,
        atol=0.001,
    ):
        raise ValueError("Unexpected original lamps")
    if np.isin(old[pairs], FIXTURES).any():
        raise ValueError("One anchor belongs to a winter garland")
    moved = points.copy()
    frame = Frame(5487, -1680, -0.469)
    for sign, idx in zip((-1, 1), FIXTURES):
        u = sign * RADIUS * 0.77
        x, z = frame.world([u, AXIS - 1.13])
        moved[idx] = [x, deck(u) + 2.695, z]
    if np.count_nonzero((moved != points).any(axis=1)) != 2:
        raise ValueError("Unexpected changed lamp count")
    new = ordered(moved)
    remapped = np.argsort(new)[old[pairs]].astype("<u4")
    if not np.array_equal(moved[new[remapped]], points[old[pairs]]):
        raise ValueError("Changed winter pair")
    output = raw[:8] + moved.tobytes()
    winterout = (
        struct.pack("<4sII", b"IKX1", zlib.crc32(moved[new]), len(remapped))
        + remapped.tobytes()
    )
    out.mkdir(exist_ok=True, parents=True)
    for name, payload in [("lamps.ikl", output), ("hiver.ikx", winterout)]:
        path = out / name
        if path.resolve() == (source / name).resolve():
            raise ValueError("Refusing to overwrite the input")
        path.write_bytes(payload)
        print(name, hashlib.sha256(payload).hexdigest())
    print(
        json.dumps(
            {
                "points": len(points),
                "winter_pairs_intact": len(pairs),
                "light_indices": FIXTURES,
                "old_xyz": points[list(FIXTURES)].tolist(),
                "new_xyz": moved[list(FIXTURES)].tolist(),
            },
            indent=2,
        )
    )


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=ROOT)
    cli.add_argument("--out", type=Path, required=True)
    args = cli.parse_args()
    realign(args.source, args.out)
