import unittest

from tools import analyse_trames as trace


class FrameBreakdown(unittest.TestCase):
    def setUp(self):
        self.row = dict(
            view="vol", frame="0", monotonic_ns="20", major_faults="0", involuntary="0"
        )
        for stage in trace.STEPS:
            self.row[stage + "_ns"] = "0"
            self.row[stage + "_thread_ns"] = "0"
        self.row.update(
            wait_ns="22000000", prefetch_ns="1500000", prefetch_thread_ns="1200000"
        )
        self.base = dict(frame="0", ms="24.0")

    def test_includes_first_and_separates_cpu_from_wall(self):
        header, detail = trace.inspect([self.row], [self.base])
        self.assertIn("1/1", header)
        self.assertIn("vol #0", detail)
        self.assertIn("attente 22.00", detail)
        self.assertIn("prefetch 1.50 mur / 1.20 fil", detail)
        self.assertIn("hors marqueurs 0.50", detail)

    def test_refuses_missing_or_shifted_frames(self):
        for rows in (
            [],
            [dict(self.row, view="fpv")],
            [dict(self.row, frame="1")],
            [dict(self.row, wait_ns="-1")],
            [dict(self.row, wait_ns="25000000")],
        ):
            with self.assertRaises(ValueError):
                list(trace.inspect(rows, [self.base]))

    def test_early_trace_camera(self):
        row = dict(self.row, view="cinema", wait_ns="12200000")
        del row["prefetch_ns"], row["prefetch_thread_ns"]
        header, detail = trace.inspect(
            [row], [dict(self.base, camera="cinema", ms="16.7")]
        )
        self.assertIn("0/1", header)
        self.assertIn("cinema #0", detail)
