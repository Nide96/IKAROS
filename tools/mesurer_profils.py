"""Comparaison visible des profils graphiques. La relecture ne lance pas le jeu."""

import csv
import hashlib
import math
import re
import struct
import subprocess
import time
from collections import defaultdict

if __package__:
    from . import mesurer_sdlgpu as sdl
else:
    import mesurer_sdlgpu as sdl

ROUTES = {"seine": "paris", "quay": "perth", "chalet": "alpine"}
PAIRS = (
    "parvis",
    "panorama",
    "sacre",
    "tertre",
    "terrasse",
    "rivoli",
    "eiffel",
    "maine",
    "catherine",
    "peintres",
)
TOWERS = (
    "eiffel-bleu",
    "maine-bleu",
    "eiffel-3km",
    "maine-3km",
    "eiffel-proche",
    "maine-proche",
)
CAMERAS = (0, 1, 2, 3)
PROFILES = ("balanced", "extreme")
EXTREMES = ("extreme125", "extreme")
EXTREMES_110 = ("extreme110", "extreme125")
NAMES = {
    "balanced": "Équilibré",
    "extreme": "Extrême",
    "extreme110": "Extrême 110 %",
    "extreme125": "Extrême 125 %",
}


def pair(extremes=False, extremes110=False):
    if extremes110 and extremes:
        raise ValueError("Une seule paire de profils est possible")
    return EXTREMES_110 if extremes110 else EXTREMES if extremes else PROFILES


def images(route, legacy=False, extremes=False, extremes110=False):
    profiles = pair(extremes, extremes110)
    base = [
        f"{rate}-{label}"
        for rate in ((60, 30) if legacy else profiles)
        for label in ("clair", "pluie", "bleu", "inverse")
    ]
    if route == "seine":
        pairs = PAIRS[:8] if legacy else PAIRS
        base.extend(
            prefix + label
            for prefix in ("", "fpv-" if profiles == PROFILES else profiles[0] + "-")
            for label in pairs
        )
        base.extend((*TOWERS, "panorama-bleu"))
    return base


def fresh(path, start):
    if path.is_symlink() or not path.is_file() or path.stat().st_mtime_ns < start:
        raise ValueError(f"{path.name} absent ou ancien")
    data = path.read_bytes()
    if not data:
        raise ValueError(f"{path.name} vide")
    if path.suffix == ".png" and (
        data[:8] != b"\x89PNG\r\n\x1a\n"
        or data[16:24] != struct.pack(">II", 1920, 1200)
        or data[-8:] != b"IEND\xaeB\x60\x82"
    ):
        raise ValueError(f"{path.name} incomplet ou de dimensions incorrectes")
    return hashlib.sha256(data).hexdigest()


def check_extent(r, quality=150):
    profile, scale, mirror = r["profile"], int(r["scale"]), int(r["mirror"])
    extreme = profile in NAMES and profile != "balanced"
    quality = {"extreme110": 110, "extreme125": 125}.get(profile, quality)
    if (
        profile not in NAMES
        or (extreme and (scale, mirror) != (quality, quality))
        or (
            not extreme
            and (scale, mirror) not in ((100, 100), (100, 90), (90, 90), (70, 70))
        )
        or int(r["shadow"]) != (3072 if extreme else 1536)
        or any(
            (int(r[w]), int(r[h])) != (1920 * n // 100, 1200 * n // 100)
            for w, h, n in (
                ("width", "height", scale),
                ("mirror_w", "mirror_h", mirror),
            )
        )
    ):
        raise ValueError(f"Définition inattendue pour {profile}")


def samples(path, route, legacy=False, quality=150, extremes=False, extremes110=False):
    profiles = (60, 30) if legacy else pair(extremes, extremes110)
    rows = defaultdict(list)
    with path.open(newline="") as src:
        for r in csv.DictReader(src):
            if not legacy:
                check_extent(r, quality)
            rate = int(r["fps"]) if legacy else r["profile"]
            key = r["section"], rate, int(r["weather"]), int(r["camera"])
            data = [
                float(r[k])
                for k in (
                    "ms",
                    "work",
                    "acquire",
                    "eye_x",
                    "eye_y",
                    "eye_z",
                    "dir_x",
                    "dir_y",
                    "dir_z",
                    "up_x",
                    "up_y",
                    "up_z",
                )
            ]
            if (
                not all(math.isfinite(x) for x in data)
                or not 0 < data[0] < 60000
                or min(data[1:3]) < 0
                or (legacy and int(r["scale"]) not in (70, 90, 100))
                or (legacy and int(r["mirror"]) not in (70, 90, 100))
                or data[0] + 0.001 < data[1] + data[2]
                or int(r["frame"]) != len(rows[key])
                or int(r["walkers"]) < 0
                or int(r["cars"]) < 0
                or abs(math.hypot(*data[6:9]) - 1.0) > 0.002
            ):
                raise ValueError(f"Trame invalide dans {path.name} {key}")
            rows[key].append(r)
    expected = {
        (route, rate, w, c) for rate in profiles for w in range(3) for c in CAMERAS
    }
    if route == "seine":
        expected.update(("butte", rate, 0, 1) for rate in profiles)
    if rows.keys() != expected or any(
        len(items) != (key[1] * 3 if legacy else 180) for key, items in rows.items()
    ):
        raise ValueError(f"Comparaison incomplète dans {path.name}")
    for key in expected:
        section, rate, w, c = key
        if c != 1 and legacy:
            continue
        if c == 1 and w == 2 and float(rows[key][len(rows[key]) // 2]["up_y"]) > -0.8:
            raise ValueError(f"Vol inversé manquant {path.name}")
        if rate == profiles[1]:
            reference = rows[section, profiles[0], w, c]
            for a, b in zip(
                rows[key], reference[::2] if legacy else reference, strict=True
            ):
                if any(
                    abs(float(a[k]) - float(b[k])) > 0.002
                    for k in (
                        "eye_x",
                        "eye_y",
                        "eye_z",
                        "dir_x",
                        "dir_y",
                        "dir_z",
                        "up_x",
                        "up_y",
                        "up_z",
                    )
                ):
                    raise ValueError(f"Caméra {c} désynchronisée dans {path.name}")
    return rows


def water(path, legacy=False, extremes=False, extremes110=False):
    profiles = pair(extremes, extremes110)
    counts = {30: 2, 60: 2} if legacy else dict.fromkeys(profiles, 2)
    with path.open(newline="") as src:
        for r in csv.DictReader(src):
            rate = int(r["fps"]) if legacy else r["profile"]
            if (
                rate not in counts
                or int(r["frame"]) != counts[rate]
                or int(r["pixels"]) != 162000
                or not 0 <= int(r["jumps16"]) <= 162000
                or not 0 <= float(r["delta"]) <= 255
                or not 0 <= float(r["second"]) <= 510
            ):
                raise ValueError(f"Sonde de reflet invalide {path.name}")
            counts[rate] += 1
    if counts != ({30: 31, 60: 61} if legacy else dict.fromkeys(profiles, 61)):
        raise ValueError("Sonde de reflet incomplète")


def counters(path, rows):
    seen = set()
    totals = defaultdict(list)
    with path.open(newline="") as src:
        for r in csv.DictReader(src):
            key = r["section"], r["profile"], int(r["weather"]), int(r["camera"])
            if key in seen or key not in rows:
                raise ValueError(f"Séquence graphique inattendue {key}")
            seen.add(key)
            ns = int(r["elapsed_ns"])
            if abs(ns - sum(float(v["ms"]) * 1e6 for v in rows[key])) > 20:
                raise ValueError(f"Durées incohérentes {key}")
            if r["gfx_ns"]:
                busy = int(r["gfx_ns"])
                if not 0 < busy <= ns:
                    raise ValueError(f"Temps graphique invalide {key}")
                totals[key[:2]].append((busy, ns))
    if seen != rows.keys():
        raise ValueError("Mesures graphiques incomplètes")
    return totals


def stats(items, profile):
    ms = sorted(float(r["ms"]) for r in items)
    n = len(ms)
    fast = profile in (60, "balanced")
    limit = 20 if fast else 40
    return (
        n,
        1000 * n / sum(ms),
        ms[math.ceil(0.99 * n) - 1],
        ms[-1],
        sum(t > limit for t in ms),
        sum(t > (16.67 if fast else 33.33) for t in ms),
        sum(t > 20.83 for t in ms),
        min(int(r["scale"]) for r in items),
        min(int(r["mirror"]) for r in items),
    )


def analyse(
    root, model, start, route, stem, device=None, extremes=False, extremes110=False
):
    if not re.fullmatch(f"profils-{route}-[0-9]{{13}}", stem):
        raise ValueError("Nom de comparatif invalide")
    base = root / "runs" / stem
    path = base.with_suffix(".txt")
    data = base.with_suffix(".csv")
    waves = base.with_name(stem + "-eau.csv")
    sums = [fresh(item, start) for item in (path, data, waves)]
    report = dict(line.split(" = ", 1) for line in path.read_text().splitlines())
    # A previous capped pass may only be read back. Never accept it as a new run.
    version = report.get("IKAROS")
    legacy = version == "profils-1"
    profiles = pair(extremes, extremes110)
    required = "profils-5" if extremes110 else "profils-4" if extremes else "profils-3"
    historic = (
        device is None
        and profiles == PROFILES
        and version in ("profils-1", "profils-2")
    )
    if version != required and not historic:
        raise ValueError(f"Version de comparatif inattendue dans {path.name}")
    load = base.with_name(stem + "-charge.csv")
    if not legacy:
        sums.append(fresh(load, start))
    for label in images(route, legacy, extremes, extremes110):
        sums.append(fresh(root / "captures" / f"{stem}-{label}.png", start))
    fingerprint = hashlib.sha256("".join(sums).encode()).hexdigest()
    gpu = sdl.device(
        report["Video driver"], report["Renderer"], report["Driver"], model
    )
    if device is not None and device != gpu:
        raise ValueError("Radeon différente entre le contexte et le rapport")
    rows = samples(
        data,
        route,
        legacy,
        125 if version == "profils-2" else 150,
        extremes,
        extremes110,
    )
    drawing = {} if legacy else counters(load, rows)
    water(waves, legacy, extremes, extremes110)
    for k, expected in {
        **(
            {}
            if legacy
            else {"Present": "immediate", "Limiter ns": "0", "Sampling Hz": "60"}
        ),
        "API": "vulkan",
        "Viewport": "1920x1200",
        "Fullscreen": "1",
        "TAA": "1",
        "MSAA": "4",
        "Traffic": "1",
        "Frames": str(sum(map(len, rows.values()))),
    }.items():
        if report[k] != expected:
            raise ValueError(f"Profil inattendu {k} dans {path.name}")
    lines = [
        stem,
        " • ".join(gpu) + " • Vulkan • 1920 × 1200 • MSAA 4× • TAA • trafic actif",
        fingerprint,
    ]
    for section in sorted({k[0] for k in rows}):
        for rate in (60, 30) if legacy else profiles:
            title = (
                "Extrême 150 %"
                if extremes and rate == "extreme"
                else NAMES.get(rate, rate)
            )
            fast = rate in (60, "balanced")
            items = [
                r
                for key, group in rows.items()
                if key[:2] == (section, rate)
                for r in group
            ]
            count, avg, p99, peak, late, nominal, fpv, scene, mirror = stats(
                items, rate
            )
            extra = ""
            if measurements := drawing.get((section, rate)):
                busy, elapsed = map(sum, zip(*measurements, strict=True))
                extra = f" • GFX {100 * busy / elapsed:.1f} % sur {len(measurements)} séquence(s)"
            lines.append(
                f"{section} • {title} • {count} images • {avg:.2f} i/s • P99 {p99:.3f} ms • "
                f"max {peak:.3f} ms • {late} au-delà de {20 if fast else 40} ms • "
                f"{nominal} au-delà de {16.67 if fast else 33.33} ms • "
                + (f"{fpv} au-delà de 20.83 ms • " if fast else "")
                + f"min. scène {scene} %, reflets {mirror} %"
                + ("" if legacy else " • limiteur 0 ns")
                + extra
            )
    return "\n".join(lines) + "\n"


def verify(root, model, job):
    name = f"bilan-profils-780m-{job['id']}.txt"
    path = root / "runs" / name
    if job["bilan"] != name or fresh(path, job["debut_ns"]) != job["sha256"]:
        raise ValueError("Bilan modifié")
    text = path.read_text()
    stems = re.findall(r"^profils-[a-z]+-[0-9]+$", text, re.MULTILINE)
    if len(stems) != len(ROUTES) or text != "".join(
        analyse(
            root,
            model,
            job["debut_ns"],
            r,
            stem,
            extremes=job.get("extremes", False),
            extremes110=job.get("extremes110", False),
        )
        for r, stem in zip(ROUTES, stems, strict=True)
    ):
        raise ValueError("Comparatif modifié")
    return text.rstrip()


def run(root, model, job, build):
    if (
        not job.get("profiles")
        or job.get("backend") != "sdlgpu"
        or job["passes"] != 1
        or not job.get("taa")
        or any(
            job.get(k)
            for k in (
                "medium",
                "mondes",
                "acro",
                "freestyle",
                "pompidou",
                "visite",
                "offscreen",
                "record",
                "coeur",
                "cite",
                "rives",
                "monuments",
            )
        )
    ):
        raise ValueError("Demande de comparaison incorrecte")
    extremes = job.get("extremes", False)
    extremes110 = job.get("extremes110", False)
    profiles = pair(extremes, extremes110)
    flags = {EXTREMES_110: ["--extremes-110"], EXTREMES: ["--extremes"], PROFILES: []}
    target = build("ikaros_gpu")
    path = root / "runs" / f"bilan-profils-780m-{job['id']}.txt"
    lines = []
    for route, city in ROUTES.items():
        print(f"Comparaison {city} • garder IKAROS au premier plan", flush=True)
        start = time.time_ns()
        try:
            output = subprocess.check_output(
                [target, "--benchmark-profils-" + city] + flags[profiles],
                cwd=root,
                stderr=subprocess.STDOUT,
                text=True,
            )
        except subprocess.CalledProcessError as e:
            raise ValueError(f"{city} • {(e.output or '')[-320:]}") from e
        checks = [
            line.split(" • ")[1:]
            for line in output.splitlines()
            if line.startswith(("Contrôle Vulkan • ", "Vulkan check • "))
        ]
        if len(checks) != 2 or checks[0] != checks[1] or len(checks[0]) != 3:
            raise ValueError(
                "Vérifications de démarrage et de fin absentes ou incohérentes"
            )
        device = sdl.device(*checks[0], model)
        names = re.findall(
            r"^Rapport • runs/(profils-[a-z]+-[0-9]+)\.txt$", output, re.MULTILINE
        )
        if len(names) != 1 or int(names[0].split("-")[-1]) < start // 1_000_000:
            raise ValueError("Rapport antérieur ou ambigu")
        lines.append(
            analyse(root, model, start, route, names[0], device, extremes, extremes110)
        )
        print(lines[-1], flush=True)
    with path.open("x") as f:
        f.writelines(lines)
    job.update(bilan=path.name, sha256=fresh(path, job["debut_ns"]))
