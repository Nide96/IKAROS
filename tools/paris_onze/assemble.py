"""Rebase only newly allocated IKH1 slots. Original IDs may not overlap."""

import re
import struct
from paris_architecture import ROOT
from paris_halles import Overlay

STACK = ("ambroise", "blum", "spectacles", "oberkampf", "voltaire")


def assemble():
    txt = (ROOT.parents[1] / "src/metro.hpp").read_text()
    names = re.findall(
        r'"([^"]+\.ikh)"',
        txt[
            txt.index("districtFiles") : txt.index(
                "static constexpr unsigned districts"
            )
        ],
    )
    start = names.index("lointain.ikh") + 1
    assert names[start:] == [name + ".ikh" for name in STACK]
    base = Overlay(ROOT, names[:start]).base
    cursor = base
    touched = set()
    for name in STACK:
        p = ROOT / (name + ".ikh")
        raw = bytearray(p.read_bytes())
        magic, original, count = struct.unpack_from("<4sII", raw)
        assert magic == b"IKH1" and 0 < count <= 2048 and original >= base
        struct.pack_into("<I", raw, 4, cursor)
        n = added = 0
        for k in range(count):
            off = 12 + k * 52
            idx, a, b, kind, detail, ntri, size = struct.unpack_from("<7I", raw, off)
            n += ntri
            assert 0 < ntri <= 50000 and 0 < size < 4000000
            if idx < base:
                assert a * b > 0 and idx not in touched
                touched.add(idx)
                continue
            assert idx == original + added and not a and not b
            struct.pack_into("<I", raw, off, cursor + added)
            added += 1
        print(
            name,
            cursor,
            "added",
            added,
            "replaced",
            count - added,
            "triangles in payload",
            n,
        )
        cursor += added
        if original != struct.unpack_from("<I", raw, 4)[0]:
            tmp = p.with_suffix(".tmp")
            tmp.write_bytes(raw)
            tmp.replace(p)
    assert Overlay(ROOT, names).base == cursor
    print(
        "Extra",
        cursor - base,
        "total",
        98677 - 2 + cursor - base,
        "replaced",
        sorted(touched),
    )


if __name__ == "__main__":
    assemble()
