"""No device opens, system changes or Polkit calls. Everything is temporary."""

import io
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest.mock import patch

import usb


class AccessTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.target = self.root / usb.RULE.name
        target_patch = patch.object(usb, "TARGET", self.target)
        target_patch.start()
        self.addCleanup(target_patch.stop)

    def test_inventory(self):
        parent = self.root / "radio"
        port = self.root / "ttyACM13"
        control = parent / "control"
        control.mkdir(parents=True)
        port.mkdir()
        (port / "device").symlink_to(control)
        (control / "bInterfaceClass").write_text("02")
        for key, value in (
            ("idVendor", "2ca3"),
            ("idProduct", "1020"),
            ("product", "C5"),
            ("bNumInterfaces", " 2\n"),
        ):
            (parent / key).write_text(value)
        detect = lambda: usb.inventory(self.root, self.root / "devices")
        self.assertEqual(detect(), [])
        (parent / "data").mkdir()
        other = parent / "data/bInterfaceClass"
        other.write_text("03")
        self.assertEqual(detect(), [])
        other.write_text("0a")
        self.assertEqual(detect(), [{self.root / "devices/ttyACM13": None}])
        (parent / "product").write_text("not a radio")
        self.assertEqual(detect(), [])

    def test_messages(self):
        fake = [{Path("/dev/ttyACM13"): False, Path("/dev/ttyACM15"): True}]
        with (
            patch.object(usb, "inventory", return_value=fake),
            patch.object(usb.subprocess, "run") as run,
        ):
            with redirect_stdout(io.StringIO()) as out:
                usb.inspect()
            run.assert_not_called()
            self.assertIn("accès refusé", out.getvalue())
            self.assertIn("lecture et écriture autorisées", out.getvalue())
            self.assertIn("Radio → Diagnostic USB → Accès USB des RC-N", out.getvalue())
            self.assertNotIn("jouer-054.sh", out.getvalue())
            self.assertNotIn("--installer-usb", out.getvalue())

    def test_changed_rule(self):
        changed = self.root / "different.rules"
        changed.write_bytes(usb.RULE.read_bytes() + b"# changed")
        with (
            patch.object(usb, "RULE", changed),
            patch.object(Path, "is_file", return_value=True),
            patch.object(usb.subprocess, "run") as run,
        ):
            with self.assertRaisesRegex(ValueError, "modifiée"):
                usb.install()
            run.assert_not_called()

    def test_menu_check_is_read_only(self):
        with patch.object(usb.subprocess, "run") as run:
            with patch.object(Path, "is_file", return_value=True):
                self.assertEqual(usb.menu(["--menu-check"]), usb.Status.READY)
            self.assertEqual(usb.menu(["--menu-install", "file"]), usb.Status.FAILED)
            with patch.object(Path, "is_file", return_value=False):
                self.assertEqual(usb.menu(["--menu-install"]), usb.Status.UNAVAILABLE)
            self.target.write_bytes(usb.RULE.read_bytes())
            self.assertEqual(usb.menu(["--menu-install"]), usb.Status.INSTALLED)
            self.target.write_text("custom")
            self.assertEqual(usb.menu(["--menu-install"]), usb.Status.CONFLICT)
            self.assertEqual(self.target.read_text(), "custom")
            run.assert_not_called()

    def test_menu_authentication(self):
        def simulate(args, **kw):
            if args[0] == "/usr/bin/udevadm":
                return
            self.assertEqual(
                args[:3],
                ["/usr/bin/pkexec", "--disable-internal-agent", "/usr/bin/install"],
            )
            self.assertEqual(args[-2:], ["/dev/stdin", self.target])
            self.assertEqual(kw["input"], usb.RULE.read_bytes())
            if code:
                raise usb.subprocess.CalledProcessError(code, args)
            self.target.write_bytes(kw["input"])

        with (
            patch.object(usb.subprocess, "run", side_effect=simulate),
            patch.object(Path, "is_file", return_value=True),
            redirect_stdout(io.StringIO()),
            redirect_stderr(io.StringIO()),
        ):
            for code, expected in [
                (126, usb.Status.CANCELLED),
                (127, usb.Status.DENIED),
                (1, usb.Status.FAILED),
                (0, usb.Status.INSTALLED),
            ]:
                self.assertEqual(usb.menu(["--menu-install"]), expected)
                self.assertEqual(self.target.exists(), code == 0)

    def test_menu_requires_installed_bytes(self):
        with (
            patch.object(usb.subprocess, "run"),
            patch.object(Path, "is_file", return_value=True),
            redirect_stdout(io.StringIO()),
            redirect_stderr(io.StringIO()),
        ):
            self.assertEqual(usb.menu(["--menu-install"]), usb.Status.FAILED)
            self.assertFalse(self.target.exists())

    def test_install_dry_run(self):
        def simulate(args, **kw):
            if args[0] == "/usr/bin/udevadm":
                self.assertEqual(args[1:], ["verify", usb.RULE])
                return
            self.assertEqual(
                args,
                [
                    "/usr/bin/pkexec",
                    "/usr/bin/install",
                    "-m",
                    "0644",
                    "-T",
                    "--",
                    "/dev/stdin",
                    self.target,
                ],
            )
            self.target.write_bytes(kw["input"])

        with (
            patch.object(usb.subprocess, "run", side_effect=simulate) as run,
            patch.object(Path, "is_file", return_value=True),
            redirect_stdout(io.StringIO()),
        ):
            usb.install()
            usb.install()
            self.assertEqual(run.call_count, 2)
            self.assertEqual(self.target.read_bytes(), usb.RULE.read_bytes())
            self.target.write_text("local custom rule")
            with self.assertRaises(ValueError):
                usb.install()
            self.target.unlink()
            self.target.symlink_to(self.root / "missing")
            with self.assertRaises(ValueError):
                usb.install()
            self.assertEqual(run.call_count, 2)


if __name__ == "__main__":
    unittest.main()
