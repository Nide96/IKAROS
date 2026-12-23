"""Calibrated material observations for the Canopée and Saint-Eustache.

Read the four original files listed in docs/v57/halles.md. Extract only
architectural regions. Each IKF layer contains scalar response and two
slopes, not an RGB photograph. These are shading cues, not stereo depth.
"""

import argparse
import hashlib
import io
import math
import struct
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

ROOT = Path(__file__).resolve().parents[1]
DIGESTS = {
    "southscale": "aec8a88ca6eb5333a7ae5d7eca3aca74f1a9df179d7ad3643d7845fe6e551b54",
    "sud": "246489fd2d0476f1ebd3deb89e4d8cd5f51b7082cbced8ab67a00cab2499ae77",
    "eustache15": "b1c5d162782966ecbc934e3bbb917566d2a90bfb9cfdb60a4a66e7939a46ab2f",
    "halles6": "e7d571047c72183e16d3f7fc79358f3c4583a32420dd58664a685860b34e19ba",
}
SIDE = 768
V, U = (np.indices((SIDE, SIDE)) + 0.5) / SIDE


def measure(directory, name, x, y, digests=DIGESTS):
    path = directory / (name + ".jpg")
    with path.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != digests[name]:
            raise ValueError(f"Unverified observation {path.name}")
    with Image.open(path) as a:
        x0, y0 = int(x.min()) - 3, int(y.min()) - 3
        area = (x0, y0, math.ceil(x.max()) + 3, math.ceil(y.max()) + 3)
        if x0 < 0 or y0 < 0 or area[2] > a.width or area[3] > a.height:
            raise ValueError("Material patch outside photograph")
        raw = np.asarray(a.crop(area).convert("L"), dtype=np.float32)
    return ndi.map_coordinates(raw, [y - y0, x - x0], order=1)


def plane_panorama(directory, name, span, top, bottom, azimuth, distance, height):
    # Equirectangular calibrated panoramas (12288 x 6144), not pinhole crops.
    focal = 12288 / math.tau
    u, y = (U - 0.5) * span, top + (bottom - top) * V - height
    x = azimuth + focal * np.arctan(u / distance)
    row = 3072.0 - focal * np.arctan2(y, np.hypot(u, distance))
    return measure(directory, name, x, row)


def gable(directory):
    # Horizontal stations from the clock, rose centre and lower moulding.
    # Mask all pixels beyond the sloping cornice, towers and the sky.
    u = (U - 0.5) * 9.56
    y = 55.71 - 26.06 * V
    x = 3400.0 + (191.0 + 7.4 * V + u * (20.59 + 0.47 * V)) * (1220.0 / 383.0)
    z = 800.0 + (21.3 + V * 607.0) * (1220.0 / 383.0)
    m = measure(directory, "southscale", x, z)
    distance = np.minimum(4.62, 0.494 * (55.68 - y)) - abs(u)
    envelope = np.clip((distance - 0.09) * 4.0, 0, 1)
    return np.where(envelope > 0, m, 202.0), envelope


def clerestory(directory):
    # Glazing strip above the patio. Limit the sample to the upper floor,
    # away from signs, shoppers, and ground-level reflections.
    t = U / (1.0 + 0.38 * (1.0 - U))
    x = 46.0 + 350.0 * t
    top = 149.0 + 0.273 * (x - 46.0)
    bottom = 194.0 + 0.319 * (x - 46.0)
    y = top + V * (bottom - top)
    k = 2048.0 / 588.0
    return measure(directory, "halles6", k * x, k * y)


def material(tone, gain, mask=1.0):
    # Retain short-range shadow/reflectance cues, remove illumination gradients.
    smooth = ndi.gaussian_filter(tone, 0.87)
    diffuse = ndi.gaussian_filter(tone, 21.0)
    detail = (smooth - diffuse) / np.maximum(62.0, diffuse)
    response = np.clip(0.5 + detail * gain * mask, 0.135, 0.833)
    dy, dx = np.gradient(ndi.gaussian_filter(response, 1.24))
    raw = np.stack((response, 0.5 - dx * 1.72, 0.5 - dy * 1.72), axis=2)
    return np.rint(255 * np.clip(raw, 0.0, 1.0)).astype("u1")


def build(directory, path):
    top, mask = gable(directory)
    portal = plane_panorama(directory, "sud", 12.56, 21.67, 10.02, 8917.0, 9.41, 10.39)
    lancet = plane_panorama(directory, "eustache15", 4.33, 19.14, 12.96, 8838.0, 6.78, 10.74)
    upper = clerestory(directory)
    layers = (
        material(top, 0.72, mask),
        material(portal, 0.67),
        material(lancet, 0.51),
        material(upper, 0.55),
    )
    write_layers(layers, path)


def write_layers(layers, path):
    archive = bytearray(struct.pack("<4sII", b"IKF1", len(layers), SIDE))
    for rgb in layers:
        stream = io.BytesIO()
        Image.fromarray(rgb).save(stream, "JPEG", quality=94, subsampling=0, optimize=True)
        data = stream.getvalue()
        archive.extend(struct.pack("<I", len(data)))
        archive.extend(data)
    path.write_bytes(archive)
    print(f"{len(layers)} layers, {len(archive)} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/paris/halles.ikf")
    args = parser.parse_args()
    build(args.directory, args.output)
