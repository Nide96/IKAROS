"""Decode the pinned, meshopt-compressed Codriver assets into local metric triangles."""

import ctypes as ct
import json
import struct

import numpy as np
from paris_fetch import DATA, E, N
from pyproj import Transformer

projection = Transformer.from_crs(4326, 2154, always_xy=True)


def local(lon, lat):
    e, n = projection.transform(lon, lat)
    return np.array([e - E, N - n])


def triangles(name, lod):
    asset = json.loads((DATA / (name + ".json")).read_bytes())
    origin = local(*asset["origin"])
    north = local(asset["origin"][0], asset["origin"][1] + 0.0001) - origin
    x, z = north / np.linalg.norm(north)
    rotate = np.array([[-z, 0, x], [0, 1, 0], [-x, 0, -z]])
    b = (DATA / f"{name}-{lod}.glb").read_bytes()
    n = struct.unpack_from("<I", b, 12)[0]
    doc = json.loads(b[20 : 20 + n])
    data = b[28 + n :]
    lib = ct.CDLL(str(DATA / "libmesh.so"))

    def decode(index, dim):
        a = doc["accessors"][index]
        ext = doc["bufferViews"][a["bufferView"]]["extensions"][
            "EXT_meshopt_compression"
        ]
        assert ext.get("filter", "NONE") == "NONE"
        start, length = ext.get("byteOffset", 0), ext["byteLength"]
        count, stride = ext["count"], ext["byteStride"]
        dest = ct.create_string_buffer(count * stride)
        decoder = {
            "ATTRIBUTES": lib.meshopt_decodeVertexBuffer,
            "INDICES": lib.meshopt_decodeIndexSequence,
            "TRIANGLES": lib.meshopt_decodeIndexBuffer,
        }[ext["mode"]]
        if decoder(
            dest,
            ct.c_size_t(count),
            ct.c_size_t(stride),
            ct.c_char_p(data[start : start + length]),
            ct.c_size_t(length),
        ):
            raise ValueError(f"Cannot decode {name} field {index}")
        dtype = np.dtype(
            {5122: "<i2", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]]
        )
        arr = np.ndarray(
            (a["count"], dim),
            dtype,
            dest,
            a.get("byteOffset", 0),
            (stride, dtype.itemsize),
        )
        if a.get("normalized"):
            return np.maximum(-1.0, arr.astype(float) / np.iinfo(dtype).max)
        return arr.copy()

    def walk(index, parent):
        nd = doc["nodes"][index]
        if "matrix" in nd:
            matrix = np.array(nd["matrix"]).reshape(4, 4).T
        else:
            assert "rotation" not in nd
            matrix = np.diag([*nd.get("scale", [1.0, 1.0, 1.0]), 1.0])
            matrix[:3, 3] = nd.get("translation", [0, 0, 0])
        frame = parent @ matrix
        for child in nd.get("children", []):
            yield from walk(child, frame)
        if "mesh" in nd:
            for prim in doc["meshes"][nd["mesh"]]["primitives"]:
                pos = decode(prim["attributes"]["POSITION"], 3)
                indices = decode(prim["indices"], 1).reshape(-1, 3)
                pos = (pos @ frame[:3, :3].T + frame[:3, 3]) @ rotate
                pos[:, [0, 2]] += origin
                mat = doc["materials"][prim["material"]]
                color = (
                    np.array(mat["pbrMetallicRoughness"]["baseColorFactor"][:3])
                    ** (1 / 2.2)
                    * 255
                )
                yield mat["name"], color, pos[indices]

    for node in doc["scenes"][doc.get("scene", 0)]["nodes"]:
        yield from walk(node, np.eye(4))


if __name__ == "__main__":
    for file in sorted(DATA.glob("paris-*.json")):
        print(file.stem)
        for mat, color, verts in triangles(file.stem, "near"):
            print(
                mat,
                color.round(),
                len(verts),
                verts.min((0, 1)).round(2),
                verts.max((0, 1)).round(2),
            )
