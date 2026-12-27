"""Vérifier le périphérique SDL GPU actif et les captures de contrôle de Vulkan."""

import csv
import hashlib
import math
import re
import struct
import subprocess
import time
import zlib

if __package__:
    from .renderer_check import check_renderer
else:
    from renderer_check import check_renderer

VERSION = "0.50.0"
# Chaque archive garde les contrôles de sa génération de mesures.
PEDESTRIAN_VERSIONS = (VERSION, "0.50.0-rc.2", "0.50.0-rc.1", "0.46.0", "0.42.0", "0.41.0", "0.40.0", "0.31.0", "0.30.0", "0.23.0-dev", "0.22.0-rc.1+paris", "0.22.0-rc.1", "0.22.0-dev", "0.21.0-rc.1", "0.21.0-dev")
CAMERA_VERSIONS = (*PEDESTRIAN_VERSIONS, "0.20.0-rc.1", "0.20.0-dev", "0.19.0-rc.1", "0.19.0-dev", "0.18.0-dev")
FEATURE_VERSIONS = (*CAMERA_VERSIONS, "0.17.1-dev")
CAMERAS = ("fpv", "poursuite", "cinema", "verticale")
CAMERA_FRAMES = 300
HISTORICAL = "0.17.0-dev"
WORLDS = {"perth": "Perth / Elizabeth Quay (IKQ1)", "alpine": "Lac alpin (IKL1)"}
FEATURES = {
    "Tree culling": "compute",
    "Weather simulation": "compute",
    "Temporal sample": "8",
    "Occlusion": "depth",
}


def device(video, renderer, driver, model):
    # SDL reports the name from the selected VkPhysicalDevice. Examples include
    # "AMD Radeon 780M Graphics (RADV PHOENIX)" and its bare product name.
    check_renderer(renderer)
    check_renderer(driver)
    if (
        video != "wayland"
        or not re.fullmatch(r"(?:Mesa )?RADV", driver, re.IGNORECASE)
        or not re.search(r"\b" + re.escape(model) + r"\b", renderer, re.IGNORECASE)
    ):
        raise ValueError(
            f"Vulkan · périphérique refusé ({video}, {renderer}, {driver})"
        )
    return video, renderer, driver


def check_protocol(report, *, live, taa=False, medium=False):
    version = report.get("IKAROS")
    taa = taa or medium
    if report.get("API", "").casefold() != "vulkan" or version not in (
        *FEATURE_VERSIONS,
        HISTORICAL,
    ):
        raise ValueError(f"Rapport SDL GPU incompatible avec IKAROS {VERSION}")
    if live and version != VERSION:
        raise ValueError(f"Ancien protocole SDL GPU {version} réservé aux archives.")
    settings = {
        "MSAA": "4",
        "Lighting": "1",
        "Weather": "variable" if medium else "clear",
        "Temporal AA": "on" if taa else "off",
        "Present": "immediate",
        "Reflection": "1920 x 1200",
        "Timing": "CPU frame intervals, final queue drained",
    }
    if version in FEATURE_VERSIONS:
        settings.update(FEATURES)
    elif taa or not FEATURES.keys().isdisjoint(report):
        raise ValueError(f"Ancien protocole SDL GPU {version} réservé aux archives.")
    world = report.get("Map") in WORLDS.values()
    if world and (not medium or "Paris activity" in report or "Dynamic city" in report):
        raise ValueError("Profil ou activité incompatible avec Perth ou le lac alpin.")
    if not world and ("Dynamic scene" in report or "Scene activity" in report):
        raise ValueError("Activité de scène incompatible avec le parcours.")
    if medium:
        settings.update({"Profile": "medium", "Frame cap": "60"})
        if version in CAMERA_VERSIONS:
            settings["Camera frames"] = str(CAMERA_FRAMES)
            if report.get("Optimizations") not in {"reference", "adaptive"}:
                raise ValueError("Profil d'optimisation Vulkan absent.")
        if world:
            settings["Dynamic scene"] = "on"
            settings["Scene activity"] = (
                "quay" if report["Map"] == WORLDS["perth"] else "alpine"
            )
        else:
            settings["Dynamic city"] = "on"
            # Older 0.17.1-dev archives predate the winter activity counters.
            if live or "Paris activity" in report:
                settings["Paris activity"] = "winter"
        minimum = report.get("Quality min", "")
        maximum = report.get("Quality max", "")
        if (
            not re.fullmatch(r"[0-9]+", report.get("Adaptive changes", ""))
            or not re.fullmatch(r"[0-2]", minimum)
            or not re.fullmatch(r"[0-2]", maximum)
            or int(minimum) > int(maximum)
        ):
            raise ValueError(
                "Évolution de qualité absente ou incohérente en profil Moyen."
            )
    elif "Paris activity" in report:
        raise ValueError("Activité hivernale réservée au profil Moyen.")
    elif report.get("Profile") == "medium" or report.get("Frame cap", "0") != "0":
        raise ValueError("Rapport plafonné incompatible avec un essai sans limite.")
    for key, value in settings.items():
        if report.get(key) != value:
            raise ValueError(f"Vulkan • {key} doit valoir {value}")
    if taa:
        history = report.get("Temporal frames", "")
        frames = int(report["Frames"])
        resets = 0
        if (
            medium
            and version in CAMERA_VERSIONS
            and report["Optimizations"] == "adaptive"
        ):
            resets = int(report.get("Resolution resets", "-1"))
            # A reduction needs two sustained steps. A recovery needs 150 frames.
            if not 0 <= resets <= 1 + frames // 75:
                raise ValueError("Nombre de changements de résolution incohérent.")
        if (
            not re.fullmatch(r"[0-9]+", history)
            or not frames - 4 - resets <= int(history) <= frames
        ):
            raise ValueError("Nombre de trames TAA absent ou incohérent.")
    elif report.get("Temporal frames", "0") != "0":
        raise ValueError("Accumulation temporelle avec TAA désactivé.")
    return version


def check_report(report, model, startup, *, taa=False, medium=False):
    check_protocol(report, live=startup is not None, taa=taa, medium=medium)
    active = device(report["Video driver"], report["Renderer"], report["Driver"], model)
    if startup is not None and active != startup:
        raise ValueError("Le périphérique Vulkan diffère du contrôle initial.")


def check_image(image):
    """Validate the PNG chunks, including the compressed pixels, without Pillow."""
    digest = hashlib.sha256()
    with image.open("rb") as f:
        if f.read(8) != b"\x89PNG\r\n\x1a\n":
            raise ValueError(f"Capture Vulkan incompatible • {image}")
        first = True
        pixels = False
        while len(head := f.read(8)) == 8:
            length, kind = struct.unpack(">I4s", head)
            if length > 16 * 1024 * 1024:
                break
            data = f.read(length)
            if len(data) != length or f.read(4) != struct.pack(
                ">I", zlib.crc32(kind + data)
            ):
                break
            if first:
                if (
                    kind != b"IHDR"
                    or length != 13
                    or data[:8] != struct.pack(">II", 1920, 1200)
                ):
                    break
                first = False
            elif kind == b"IDAT" and length:
                digest.update(data)
                pixels = True
            elif kind == b"IEND":
                if pixels and not length and not f.read(1):
                    return digest.digest()
                break
    raise ValueError(f"Capture Vulkan tronquée ou incorrecte • {image}")


def camera_path(path):
    return path.with_name("cameras-" + path.stem + ".csv")


def camera_samples(path):
    """Read the exact bytes covered by the summary, including camera order."""
    source = camera_path(path)
    if source.is_symlink() or not source.is_file():
        raise ValueError(f"Trace des caméras absente ou lien • {source}")
    data = source.read_bytes()
    reader = csv.DictReader(data.decode().splitlines())
    columns = ["camera", "frame", "ms", "work_ms", "scale_pct", "quality"]
    if reader.fieldnames not in (columns, columns + ["reflection_pct"]):
        raise ValueError("Colonnes des caméras incorrectes.")
    rows = list(reader)
    if len(rows) != CAMERA_FRAMES * len(CAMERAS):
        raise ValueError("Séquence de caméras incomplète.")
    for i, row in enumerate(rows):
        if (
            None in row
            or None in row.values()
            or row["camera"] != CAMERAS[i // CAMERA_FRAMES]
            or row["frame"] != str(i % CAMERA_FRAMES)
            or row["scale_pct"] not in ("90", "100")
            or row.get("reflection_pct", "100") not in ("90", "100")
            or int(row.get("reflection_pct", "100")) > int(row["scale_pct"])
            or row["quality"] not in ("0", "1", "2")
        ):
            raise ValueError(f"Caméra incorrecte à l’image {i}.")
        ms, work = float(row["ms"]), float(row["work_ms"])
        if (
            not math.isfinite(ms)
            or ms < 1000 / 60 - 0.05
            or not 0 < work <= ms + 0.0001
        ):
            raise ValueError(f"Mesure de caméra invalide à l’image {i}.")
    return rows, hashlib.sha256(data).hexdigest()


def check_files(path, start_ns, *, live=False, taa=False, medium=False):
    stamp = int(path.stem.rsplit("-", 1)[1])
    if stamp < start_ns // 1_000_000:
        raise ValueError("Horodatage Vulkan antérieur à la mesure.")

    def fresh(item):
        if (
            item.is_symlink()
            or not item.is_file()
            or item.stat().st_mtime_ns < start_ns
        ):
            raise ValueError(f"Fichier absent, périmé ou lien • {item}")

    fresh(path)
    fresh(path.with_suffix(".csv"))
    fields = [
        line.split(" = ", 1) for line in path.read_text().splitlines() if " = " in line
    ]
    report = dict(fields)
    if len(report) != len(fields):
        raise ValueError(f"Champ de rapport Vulkan dupliqué • {path}")
    version = check_protocol(report, live=live, taa=taa, medium=medium)
    # The temporal pair is captured after timing and may legitimately be identical.
    suffixes = ["", "-meteo"]
    if version in FEATURE_VERSIONS:
        suffixes.extend(("-taa", "-brut"))
    if version in CAMERA_VERSIONS and medium:
        fresh(camera_path(path))
        suffixes.extend("-" + name for name in CAMERAS)
        if report["Optimizations"] == "adaptive":
            suffixes.extend(("-reflet90", "-scene90", "-scene100"))
    if "Scene activity" in report:
        suffixes.extend(("-bleu", "-vie", "-noel"))
    elif medium:
        with path.with_suffix(".csv").open() as trace:
            if "tiles_reused" in trace.readline().strip().split(","):
                suffixes.extend(("-bleu", "-vie"))
        if report.get("Paris activity") == "winter":
            suffixes.append("-noel")
    if version in PEDESTRIAN_VERSIONS and medium and not path.stem.startswith("sdlgpu-alpine-"):
        suffixes.append("-passants")
    hashes = {}
    for suffix in suffixes:
        image = path.parent.parent / "captures" / (path.stem + suffix + ".png")
        fresh(image)
        hashes[suffix] = check_image(image)
    if (
        version in CAMERA_VERSIONS
        and medium
        and len({hashes["-" + c] for c in CAMERAS}) != len(CAMERAS)
    ):
        raise ValueError("Captures des caméras identiques.")
    if hashes[""] == hashes["-meteo"]:
        raise ValueError(f"Captures normales et météo identiques • {path.stem}")


def run_one(root, binary, route, model, *, taa=False, medium=False):
    start_ns = time.time_ns()
    cmd = [binary, f"--benchmark-{route}"]
    if medium:
        cmd.append("--medium")
    elif taa:
        cmd.append("--taa")
    try:
        out = subprocess.check_output(
            cmd,
            cwd=root,
            text=True,
            stderr=subprocess.STDOUT,
        )
    except subprocess.CalledProcessError as exc:
        # Keep the renderer's error visible to the requesting session.
        detail = (exc.output or "").strip().splitlines()
        last = detail[-1][:260] if detail else "aucune sortie"
        raise ValueError(f"{route} • SDL GPU ({exc.returncode}) • {last}") from exc
    checks = [
        line.split(" • ")[1:]
        for line in out.splitlines()
        if line.startswith("Contrôle Vulkan • ")
    ]
    if len(checks) != 2 or any(len(row) != 3 or row != checks[0] for row in checks):
        raise ValueError(
            "Contrôle initial ou final du périphérique Vulkan absent ou incohérent."
        )
    startup = device(*checks[0], model)
    reports = re.findall(
        rf"^Rapport • (runs/sdlgpu-{route}-\d+\.txt)$", out, re.MULTILINE
    )
    if len(reports) != 1:
        raise ValueError("Rapport Vulkan absent, inattendu ou dupliqué.")
    path = root / reports[0]
    check_files(path, start_ns, live=True, taa=taa, medium=medium)
    return path, startup
