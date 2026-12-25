"""Contrôle du vol Acro Vulkan. L'analyse et la relecture restent hors GPU."""

import csv
import hashlib
import math
import re
import subprocess
import time
from statistics import median

if __package__:
    from . import mesurer_sdlgpu as sdl
    from .renderer_check import check_renderer
else:
    import mesurer_sdlgpu as sdl
    from renderer_check import check_renderer

MAPS = ("alpine", "perth", "paris")
ORIGINAL = {"roll": 120, "flip": 120, "recovery": 180, "slalom": 180, "fast": 180}
MOVES = {**ORIGINAL, "sink": 180, "roll_left": 120}
LEGACY = (2, 3, 3, 2)
PHASE4 = (3, 4, 4, 3)
ORDER = (4, 5, 5, 4)
COSTS = "record_ms,wait_ms,acquire_ms,dir_y,uploads,blocks,sweep"
FIELDS = "tick,x,y,z,vx,vy,vz,newton,rpm,yaw_peak,rate_peak,vmin,vmax"
TAIL = "ms,physics_ms,quality,scale_pct,reflection_pct"


def fresh(path, ns):
    if path.is_symlink() or not path.is_file() or path.stat().st_mtime_ns < ns:
        raise ValueError(f"Fichier absent, périmé ou lien • {path}")
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_csv(path, columns):
    with path.open() as stream:
        reader = csv.reader(stream)
        if next(reader, None) != columns.split(","):
            raise ValueError(f"En-tête incorrect • {path}")
        return list(reader)


def moves(phases):
    return MOVES if phases[0] == 4 else ORIGINAL


def fields(phases):
    return FIELDS + (",wake,yaw_dps,roll_dps" if phases == ORDER else "")


def sequence(phases):
    for i, phase in enumerate(phases, 1):
        for move, count in moves(phases).items():
            for n in range(1, count + 1):
                yield str(i), str(phase), move, str(8 * n)


def order(job):
    version = job.get("acro_version", 1)
    if type(version) is not int or version not in (1, 2):
        raise ValueError("Version Acro inconnue")
    if "acro_course" in job:
        if (
            version != 2
            or type(job["acro_course"]) is not int
            or job["acro_course"] != 3
        ):
            raise ValueError("Parcours Acro inconnu")
        return ORDER
    return LEGACY if version == 1 else PHASE4


def reference(path, phases=ORDER):
    columns = "map,phase,move," + fields(phases)
    rows = read_csv(path, columns)
    expected = [
        (world, phase, move, tick)
        for world in MAPS
        for _, phase, move, tick in sequence(phases[:2])
    ]
    if len(rows) != len(expected):
        raise ValueError("Référence Acro incomplète")
    result = {}
    for key, row in zip(expected, rows):
        if len(row) != len(columns.split(",")) or tuple(row[:4]) != key:
            raise ValueError("Ordre de référence incorrect")
        result[key] = list(map(float, row[4:]))
    return result


def controls(phases=ORDER):
    return [
        (str(i), str(phases[0]), "flip", str(8 * n))
        for i in range(5, 9)
        for n in range(1, MOVES["flip"] + 1)
    ]


def compare(rows, world, ref, medium, phases=ORDER, *, offscreen=False):
    """Match every timed frame to a separately compiled headless Flight::tick run."""
    recent = phases != LEGACY
    diagnostic = recent and world == "paris" and medium
    expected = list(sequence(phases)) + (controls(phases) if diagnostic else [])
    if len(rows) != len(expected):
        raise ValueError("Vol Acro incomplet")
    grouped = {phase: [] for phase in phases}
    control = {False: [], True: []}
    activated = set()
    directions = {}
    end = 19 if phases == ORDER else 16
    for key, row in zip(expected, rows):
        if len(row) != end + (12 if recent else 5) or tuple(row[:4]) != key:
            raise ValueError(f"Ordre de vol incorrect • {key}")
        run, phase, move, tick = key
        target = ref[world, phase, move, tick]
        if not all(
            math.isclose(float(x), y, rel_tol=0.0, abs_tol=1e-5) and math.isfinite(y)
            for x, y in zip(row[4:end], target, strict=True)
        ):
            raise ValueError(f"Vol différent de la référence CPU • {key}")
        if phases == ORDER and not 0 <= float(row[16]) <= 1:
            raise ValueError(f"Sillage incorrect • {key}")
        costs = row[end:]
        ms, physics = map(float, costs[:2])
        tier, scale, reflection = map(int, costs[2:5])
        sweep = float(costs[11]) if recent else 0
        rotating = (scale, reflection) == (70, 70) and sweep >= 0.19999
        if (
            not math.isfinite(ms)
            or not 0 < physics <= ms
            or tier not in (0, 1, 2)
            or (
                not rotating
                and (scale, reflection) not in ((100, 100), (100, 90), (90, 90))
            )
            or (medium and ms < 1000 / 60 - 0.05)
            or (not medium and (tier, scale, reflection) != (2, 100, 100))
        ):
            raise ValueError(f"Temps ou qualité incorrects • {key}")
        if recent:
            record, wait, acquire, look = map(float, costs[5:9])
            uploads, blocks = map(int, costs[9:11])
            if not (
                record > 0
                and wait >= 0
                and acquire >= 0
                and physics <= record + 1e-5
                and record + wait + acquire <= ms + 1e-5
                and (medium or offscreen) == (wait > 0)
                and (not offscreen or acquire == 0)
                and -1.00001 <= look <= 1.00001
                and min(uploads, blocks) >= 0
                and 0 <= sweep <= 1
            ):
                raise ValueError(f"Décomposition du rendu incorrecte • {key}")
            if sweep > 0:
                if not diagnostic or run in ("5", "8") or move != "flip":
                    raise ValueError(f"Adaptation visuelle inattendue • {key}")
                activated.add(run)
            if int(run) > 4:
                if abs(directions.setdefault(tick, look) - look) > 1e-5:
                    raise ValueError("Caméra différente entre les flips témoins")
                control[run in ("6", "7")].append(ms)
                continue
        grouped[int(phase)].append((ms, physics, scale, reflection))
    if diagnostic and activated != {"1", "2", "3", "4", "6", "7"}:
        raise ValueError("Adaptation absente pendant le flip")
    stats = []
    for phase, values in grouped.items():
        ms, physics, scales, reflections = zip(*values)
        times = sorted(ms)
        n = len(times)
        worst = times[-max(1, n // 100) :]
        stats.append(
            f"  Phase {phase} • {n} images • {1000 * n / sum(times):.2f} FPS • 1 % bas {1000 * len(worst) / sum(worst):.2f} • "
            f"P99 {times[int(0.99 * (n - 1))]:.2f} ms • max {times[-1]:.2f} ms • > 20,83 ms {sum(x > 1000 / 48 for x in ms)} • "
            f"physique médiane {median(physics) * 1000:.1f} µs • scène/reflet min {min(scales)}/{min(reflections)} %"
        )
    if diagnostic:
        for enabled, ms in control.items():
            label = "activée" if enabled else "désactivée"
            stats.append(
                f"  Flip de contrôle phase {phases[0]} • adaptation {label} • {len(ms)} images • "
                f"max {max(ms):.2f} ms • > 20,83 ms {sum(t > 1000 / 48 for t in ms)}"
            )
    return stats


def inspect(
    root,
    model,
    stem,
    world,
    ref,
    ns,
    medium,
    startup=None,
    *,
    phases=ORDER,
    offscreen=False,
    version=sdl.VERSION,
):
    prefix = "acrotexture" if offscreen else "acro"
    if (
        not re.fullmatch(rf"{prefix}-{world}-[0-9]+", stem)
        or int(stem.rsplit("-", 1)[1]) < ns // 1_000_000
    ):
        raise ValueError("Rapport Acro inattendu ou ancien")
    txt = root / "runs" / (stem + ".txt")
    data = txt.with_suffix(".csv")
    png = root / "captures" / (stem + ".png")
    hashes = [fresh(p, ns) for p in (txt, data, png)]
    sdl.check_image(png)
    lines = txt.read_text().splitlines()
    report = dict(s.split(" = ", 1) for s in lines)
    recent = phases != LEGACY
    diagnostic = recent and world == "paris" and medium
    expected = {
        "IKAROS": version,
        "API": "vulkan",
        "Window": "none" if offscreen else "1920 x 1200",
        "Present": "offscreen" if offscreen else "immediate",
        "MSAA": "4",
        "Temporal AA": "on",
        "Camera": "fpv",
        "Map": world,
        "Protocol": "acro-v3"
        if phases == ORDER
        else "acro-v2"
        if recent
        else "acro-v1",
        "Profile": "medium" if medium else "standard",
        "Frame cap": "60" if medium else "0",
        "Ticks per frame": "8",
        "Phases": "".join(map(str, phases)),
        "Frames": str(
            sum(moves(phases).values()) * len(phases)
            + (len(controls(phases)) if diagnostic else 0)
        ),
    }
    if recent:
        expected["Target"] = "1920 x 1200"
        expected["Flip control"] = "off/on/on/off" if diagnostic else "none"
    if (
        len(report) != len(lines)
        or any(report.get(k) != v for k, v in expected.items())
        or not 0 <= int(report["Restarts"]) <= 8
    ):
        raise ValueError("Protocole Acro incompatible")
    device = sdl.device(
        report["Video driver"], report["Renderer"], report["Driver"], model
    )
    check_renderer(device[1], model)
    if startup is not None and device != startup:
        raise ValueError("Le périphérique actif a changé")
    tail = TAIL + ("," + COSTS if recent else "")
    stats = compare(
        read_csv(data, "pass,phase,move," + fields(phases) + "," + tail),
        world,
        ref,
        medium,
        phases,
        offscreen=offscreen,
    )
    return [
        f"{stem} • {device[0]} • {device[1]} • {device[2]} • reprises de mesure {report['Restarts']}",
        *stats,
        "  SHA256 rapport / vol / capture • " + " ".join(hashes),
    ]


def summary(root, model, job, stems, *, version=sdl.VERSION):
    medium = job.get("medium", False)
    profile = "Moyen dynamique limité à 60 FPS" if medium else "Standard sans limite"
    source = root / "runs" / f"reference-acro-{job['id']}.csv"
    digest = fresh(source, job["debut_ns"])
    phases = order(job)
    ref = reference(source, phases)
    offscreen = job.get("offscreen", False)
    if offscreen:
        profile += " • hors écran, fin Vulkan attendue à chaque image"
    parts = [
        f"IKAROS {version} • Acro libre FPV • Vulkan • 1920 × 1200 • MSAA 4× • TAA • {profile}",
        "Phases "
        + "/".join(map(str, phases))
        + " • intervalles côté hôte, file vidée en fin de figure • 8 pas de physique par image",
        f"Référence CPU • {source.name} • SHA256 {digest}",
    ]
    for world, stem in zip(MAPS, stems, strict=True):
        parts.extend(
            inspect(
                root,
                model,
                stem,
                world,
                ref,
                job["debut_ns"],
                medium,
                phases=phases,
                offscreen=offscreen,
                version=version,
            )
        )
    return "\n".join(parts) + "\n"


def verify(root, model, job):
    prefix = "acrotexture" if job.get("offscreen") else "acro"
    if job["bilan"] != f"bilan-{prefix}-780m-{job['id']}.txt" or not re.fullmatch(
        "[0-9a-f]{24}", job["id"]
    ):
        raise ValueError("Nom de bilan Acro invalide")
    path = root / "runs" / job["bilan"]
    if fresh(path, job["debut_ns"]) != job["sha256"]:
        raise ValueError("Bilan Acro modifié")
    text = path.read_text()
    stems = re.findall(rf"^({prefix}-[a-z]+-\d+) • ", text, re.MULTILINE)
    # Only archived, hash-checked summaries can select the development build.
    version = sdl.VERSION
    for archived in (
        "0.20.0-dev", "0.20.0-rc.1", "0.21.0-dev", "0.21.0-rc.1", "0.22.0-rc.1", "0.22.0-dev",
        "0.22.0-rc.1+paris", "0.23.0-dev", "0.30.0",
    ):
        if text.startswith(f"IKAROS {archived} • "):
            version = archived
    if len(stems) != 3 or summary(root, model, job, stems, version=version) != text:
        raise ValueError("Bilan Acro différent des mesures")
    return text.rstrip()


def run(root, model, job, build):
    if not (
        order(job) == ORDER
        and job.get("taa")
        and job["backend"] == "sdlgpu"
        and job["passes"] == 1
        and not job.get("mondes")
    ):
        raise ValueError("Demande Acro invalide")
    cpu = build("acro_course_test")
    gpu = build("ikaros_gpu")
    path = root / "runs" / f"reference-acro-{job['id']}.csv"
    if path.exists() or path.is_symlink():
        raise ValueError("Référence déjà présente")
    subprocess.run([cpu, "--trace", path], cwd=root, check=True)
    ref = reference(path)
    medium = job.get("medium", False)
    stems = []
    offscreen = job.get("offscreen", False)
    prefix = "acrotexture" if offscreen else "acro"
    mode = "hors écran" if offscreen else "conserver la fenêtre au premier plan"
    for world in MAPS:
        print(f"Acro FPV • {world} • {mode}", flush=True)
        start = time.time_ns()
        cmd = [gpu, "--benchmark-acro-" + world, "--medium" if medium else "--taa"]
        if offscreen:
            cmd.append("--offscreen")
        try:
            output = subprocess.check_output(
                cmd, cwd=root, stderr=subprocess.STDOUT, text=True
            )
        except subprocess.CalledProcessError as exc:
            raise ValueError(f"Acro • {world} • {(exc.output or '')[-240:]}") from exc
        checks = [
            s.split(" • ")[1:]
            for s in output.splitlines()
            if s.startswith("Contrôle Vulkan • ")
        ]
        if len(checks) != 2 or len(checks[0]) != 3 or checks[0] != checks[1]:
            raise ValueError("Contrôles Vulkan absents ou incohérents")
        startup = sdl.device(*checks[0], model)
        names = re.findall(
            rf"^Rapport • runs/({prefix}-{world}-\d+)\.txt$", output, re.MULTILINE
        )
        if len(names) != 1:
            raise ValueError(f"Rapport absent ou dupliqué • {world}")
        inspect(
            root,
            model,
            names[0],
            world,
            ref,
            start,
            medium,
            startup,
            offscreen=offscreen,
        )
        stems.append(names[0])
    path = root / "runs" / f"bilan-{prefix}-780m-{job['id']}.txt"
    with path.open("x") as out:
        out.write(summary(root, model, job, stems))
    job.update(bilan=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
    print(verify(root, model, job))
