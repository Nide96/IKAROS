"""Read-only DJI USB inventory and an explicit, optional Linux seat rule."""

import os
import re
import subprocess
import sys
from enum import IntEnum
from hashlib import sha256
from pathlib import Path

RULE = Path(__file__).with_name("70-ikaros-rc-n3.rules")
TARGET = Path("/etc/udev/rules.d") / RULE.name
RULE_SHA256 = "dbd631e689f2f2f328908bbf674152964885fb4ca91fdc7c6e16f0db3ffd7a5b"


def field(path):
    try:
        return path.read_text().strip()
    except OSError:
        return ""


def inventory(root=Path("/sys/class/tty"), devices=Path("/dev")):
    groups = {}
    for tty in sorted(root.glob("ttyACM*")):
        if not re.fullmatch("ttyACM[0-9]+", tty.name):
            continue
        try:
            interface = (tty / "device").resolve(strict=True)
        except (OSError, RuntimeError):
            continue
        parent = interface.parent
        if (
            field(interface / "bInterfaceClass") != "02"
            or field(parent / "idVendor") != "2ca3"
            or field(parent / "idProduct") != "1020"
            or field(parent / "product") != "C5"
        ):
            continue
        classes = [field(p) for p in parent.glob("*/bInterfaceClass")]
        if (
            str(len(classes)) != field(parent / "bNumInterfaces")
            or "03" in classes
            or "" in classes
        ):
            continue
        node = devices / tty.name
        try:
            dev = node.lstat().st_rdev
            match = (
                node.is_char_device()
                and not node.is_symlink()
                and (f"{os.major(dev)}:{os.minor(dev)}" == field(tty / "dev"))
            )
        except OSError:
            match = False
        groups.setdefault(parent, {})[node] = (
            os.access(node, os.R_OK | os.W_OK) if match else None
        )
    return list(groups.values())


def inspect():
    groups = inventory()
    print(
        "DJI FPV 2 / 3 • Pour une radio reconnue comme joystick, utilise Radio → Diagnostic USB."
    )
    if not groups:
        print(
            "Aucune RC-N série C5 détectée. Vérifie le câble de données et l’alimentation."
        )
    elif len(groups) > 1:
        print("Plusieurs RC-N détectées. Ne laisse branchée qu’une radio.")
    for group in groups:
        for node, access in group.items():
            state = {
                True: "lecture et écriture autorisées",
                False: "accès refusé",
                None: "port inaccessible dans cette session ou débranché",
            }
            print(f"{node} • {state[access]}")
    if TARGET.is_symlink():
        print(f"Lien existant à vérifier • {TARGET}")
    elif TARGET.is_file() and TARGET.read_bytes() == RULE.read_bytes():
        print(
            "Règle RC-N installée. En cas de refus, rebranche la radio dans ta session locale active."
        )
    elif TARGET.exists():
        print(f"Règle différente, vérifier manuellement • {TARGET}")
    else:
        print(
            "Accès durable aux RC-N pour la session locale, en option • Radio → Diagnostic USB → Accès USB des RC-N"
        )


class Status(IntEnum):
    # Shared with menu/usb_access.hpp. A bare exit 0 does not prove installation.
    READY = 10
    INSTALLED = 11
    CONFLICT = 12
    UNAVAILABLE = 13
    INVALID = 14
    FAILED = 15
    CANCELLED = 126
    DENIED = 127


def status():
    if sha256(RULE.read_bytes()).hexdigest() != RULE_SHA256:
        return Status.INVALID
    if TARGET.is_symlink() or TARGET.exists():
        if (
            not TARGET.is_symlink()
            and TARGET.is_file()
            and sha256(TARGET.read_bytes()).hexdigest() == RULE_SHA256
        ):
            return Status.INSTALLED
        return Status.CONFLICT
    if not all(
        Path("/usr/bin", name).is_file() for name in ("pkexec", "install", "udevadm")
    ):
        return Status.UNAVAILABLE
    return Status.READY


def install(*, graphical=False):
    state = status()
    if state == Status.INSTALLED:
        print("Règle RC-N déjà installée. Rebranche la radio.")
        return
    if state == Status.CONFLICT:
        raise ValueError(f"Règle préexistante laissée intacte • {TARGET}")
    if state == Status.UNAVAILABLE:
        raise ValueError(
            f"Polkit, install ou udevadm indisponible. Règle à confier à l’administrateur • {RULE}"
        )
    if state == Status.INVALID:
        raise ValueError(f"Règle RC-N modifiée, installation annulée • {RULE}")
    # Only the single rule is installed by Polkit. Never elevate Python, the
    # launcher or a shell. Feed the verified bytes, not a path writable by a user.
    rule = RULE.read_bytes()
    if sha256(rule).hexdigest() != RULE_SHA256:
        raise ValueError(f"Règle RC-N modifiée, installation annulée • {RULE}")
    subprocess.run(["/usr/bin/udevadm", "verify", RULE], check=True)
    if RULE.read_bytes() != rule:
        raise ValueError("La règle a changé pendant sa vérification.")
    print(f"Autorisation système pour installer uniquement {TARGET}", flush=True)
    subprocess.run(
        [
            "/usr/bin/pkexec",
            *(["--disable-internal-agent"] if graphical else []),
            "/usr/bin/install",
            "-m",
            "0644",
            "-T",
            "--",
            "/dev/stdin",
            TARGET,
        ],
        input=rule,
        check=True,
    )
    if status() != Status.INSTALLED:
        raise ValueError("Contenu installé différent de la règle attendue.")
    print("Règle installée. Débranche puis rebranche la RC-N.")


def menu(args):
    """Machine-readable replies for the launcher, independent of the desktop language."""
    if args not in (["--menu-check"], ["--menu-install"]):
        return Status.FAILED
    try:
        state = status()
        if state != Status.READY or args == ["--menu-check"]:
            return state
        install(graphical=True)
        return status()
    except subprocess.CalledProcessError as error:
        if error.cmd[0] == "/usr/bin/pkexec" and error.returncode in (126, 127):
            return Status(error.returncode)
        print(error, file=sys.stderr)
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
    return Status.FAILED


if __name__ == "__main__":
    raise SystemExit(menu(sys.argv[1:]))
