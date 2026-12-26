"""Rebase the four independent Paris overlays and check all packed bytes."""

import io
import struct
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

from test_paris_coeur import PARIS
from tools.paris_quartiers89 import HEADER, NAMES, ROW, assemble
from tools.paris_quartiers90 import NAMES as NEXT


class DistrictAssembly(unittest.TestCase):
    def test_roundtrip(self):
        self.roundtrip(NAMES, 53564, 53672)

    def test_quays_and_passages(self):
        self.roundtrip(NEXT, 53672, 53806)

    def roundtrip(self, names, origin, end):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            paths = []
            start = origin
            for name in names:
                path = folder / (name + ".ikh")
                data = bytearray((PARIS / path.name).read_bytes())
                magic, base, count = HEADER.unpack_from(data)
                self.assertEqual((magic, base), (b"IKH1", start))
                HEADER.pack_into(data, 0, magic, origin, count)
                for k in range(count):
                    pos = HEADER.size + k * ROW.size
                    i = ROW.unpack_from(data, pos)[0]
                    if i >= base:
                        self.assertEqual(i, start)
                        struct.pack_into("<I", data, pos, origin + i - base)
                        start += 1
                path.write_bytes(data)
                paths.append(path)
            self.assertEqual(start, end)
            out = folder / "assembled"
            with redirect_stdout(io.StringIO()):
                assemble(paths, out, names, origin)
                for src in paths:
                    self.assertTrue(
                        (out / src.name).read_bytes() == (PARIS / src.name).read_bytes()
                    )
                # A second edit to the same inherited block must not leave
                # any partially rebased file in the install directory.
                with self.assertRaisesRegex(ValueError, "Conflicting replacement"):
                    assemble([*paths[:3], paths[0]], folder / "conflict", names, origin)
                self.assertFalse((folder / "conflict").exists())
