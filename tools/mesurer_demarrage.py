"""Un démarrage à froid puis à chaud par carte. Les caches du joueur restent intacts."""

import hashlib
import os
import re
import statistics
import subprocess
import time

if __package__:
    from .validation_vol import ROUTES, data, fresh, local_light, require, rows, sdl
else:
    from validation_vol import ROUTES, data, fresh, local_light, require, rows, sdl


ROUNDS = tuple(
    (route, state)
    for route in ("rivoli", "perth", "lac")
    for state in ("froid", "chaud")
)
STEM = r"demarrage-(?:rivoli|perth|lac)-(?:froid|chaud)-[0-9]{13}"
SHOTS = (0, 480, 18240)


def conditions(job):
    require(
        job.get("backend") == "sdlgpu"
        and job["passes"] == 1
        and job.get("taa") is True
        and job.get("startup") is True
        and not any(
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
                "profiles",
                "extremes",
                "extremes110",
                "validation",
            )
        ),
        "demande de démarrage",
    )


def inspect_log(output, model, route, state):
    checks = [
        line.split(" • ")[1:]
        for line in output.splitlines()
        if line.startswith(("Contrôle Vulkan • ", "Vulkan check • "))
    ]
    require(
        len(checks) == 2 and len(checks[0]) == 3 and checks[0] == checks[1],
        "identité au début et à la fin",
    )
    gpu = sdl.device(*checks[0], model)
    names = re.findall(rf"^Rapport • runs/({STEM})\.txt$", output, re.MULTILINE)
    require(
        len(names) == 1 and names[0].startswith(f"demarrage-{route}-{state}-"),
        "rapport du démarrage",
    )
    stats = re.findall(r"disk shader cache:\s+hits = (\d+), misses = (\d+)", output)
    hits = sum(int(h) for h, _ in stats)
    misses = sum(int(m) for _, m in stats)
    require(
        (misses > 0 and not hits) if state == "froid" else hits > 0,
        "cache Mesa non confirmé",
    )
    return names[0], gpu, hits, misses


def analyse(root, model, start, route, state, stem):
    require(re.fullmatch(STEM, stem), "nom du rapport")
    base = root / "runs" / stem
    path, csv, log = (base.with_suffix(ext) for ext in (".txt", ".csv", ".log"))
    hashes = [fresh(item, start) for item in (path, csv, log)]
    name, gpu, hits, misses = inspect_log(log.read_text(), model, route, state)
    require(
        stem == name and int(stem.rsplit("-", 1)[1]) >= start // 1_000_000,
        "date ou carte",
    )
    zones, size = local_light(route)
    light, weather = ROUTES[route][:2]
    report, _ = data(
        path,
        {
            "IKAROS": "demarrage-1",
            "Route": route,
            "Cache": state,
            "Present": "offscreen",
            "Fullscreen": 0,
            "Viewport": "1920x1200",
            "Internal": "2112x1320",
            "Mirror": "2112x1320",
            "Shadow": 3072,
            "Frames": 64,
            "Mode": "ACRO",
            "Physics Hz": 480,
            "Light": light,
            "Weather": weather,
            "Local light zones": zones,
            "Local light bytes": size,
            "Limiter ns": 0,
        },
        model,
        gpu,
    )
    times = []
    for i, row in enumerate(rows(csv)):
        ns = int(row["ns"])
        require(
            int(row["frame"]) == i and int(row["tick"]) == i * 8 and ns > 0,
            "horloge du vol",
        )
        times.append(ns)
    require(len(times) == 64, "séquence incomplète")
    device, scene, area, render, first, shaders = (
        int(report[k + " ns"])
        for k in ("Device", "Scene", "Area", "Render", "First", "Pipelines")
    )
    count = int(report["Pipelines"])
    require(
        min(device, scene, render, shaders) > 0
        and area >= 0
        and area + render == times[0]
        and device + scene + times[0] == first
        and shaders <= first + sum(times[1:])
        and 0 < int(report["Pipelines at first"]) <= count,
        "chronologie de démarrage",
    )
    if state == "chaud":
        shots = [
            fresh(root / "captures" / f"{stem}-{tick}.png", start) for tick in SHOTS
        ]
        require(len(set(shots)) == len(SHOTS), "vues de contrôle identiques")
        hashes.extend(shots)
    digest = hashlib.sha256("".join(hashes).encode()).hexdigest()
    return (
        f"{stem}\n"
        + " • ".join(gpu)
        + " • Vulkan • Extrême 110 % • hors écran\n"
        + f"{digest}\n"
        + f"Première image à {first/1e6:.2f} ms • moteur {device/1e6:.2f} • scène {scene/1e6:.2f} "
        + f"• quartier {area/1e6:.2f} • rendu {render/1e6:.2f} ms\n"
        + f"{count} pipelines en {shaders/1e6:.2f} ms • Mesa {hits} succès / {misses} défauts\n"
        + f"63 images suivantes • médiane {statistics.median(times[1:])/1e6:.2f} ms "
        + f"• maximum {max(times[1:])/1e6:.2f} ms\n"
    )


def verify(root, model, job):
    conditions(job)
    name = f"bilan-demarrage-780m-{job['id']}.txt"
    path = root / "runs" / name
    start = job["debut_ns"]
    require(
        job["bilan"] == name and fresh(path, start) == job["sha256"], "bilan modifié"
    )
    text = path.read_text()
    stems = re.findall(rf"^{STEM}$", text, re.MULTILINE)
    require(
        len(stems) == len(ROUNDS)
        and text
        == "".join(
            analyse(root, model, start, route, state, stem)
            for (route, state), stem in zip(ROUNDS, stems, strict=True)
        ),
        "pièces justificatives modifiées",
    )
    return text.rstrip()


def run(root, model, job, build):
    conditions(job)
    target = build("ikaros_gpu")
    path = root / "runs" / f"bilan-demarrage-780m-{job['id']}.txt"
    folder = root / ".work" / f"demarrage-{job['id']}"
    folder.mkdir(parents=True, exist_ok=False)
    lines = []
    for route, state in ROUNDS:
        cache = folder / route
        if state == "froid":
            cache.mkdir()
            require(not any(cache.iterdir()), "cache initial non vide")
        else:
            require(
                not cache.is_symlink() and any(cache.iterdir()),
                "cache précédent absent",
            )
        env = os.environ.copy()
        env.update(
            XDG_CACHE_HOME=str(cache),
            MESA_SHADER_CACHE_DIR=str(cache),
            MESA_SHADER_CACHE_SHOW_STATS="true",
            MESA_SHADER_CACHE_DISABLE="false",
        )
        print(f"Démarrage • {route} • {state}", flush=True)
        start = time.time_ns()
        try:
            output = subprocess.check_output(
                [target, f"--demarrage-{route}", f"--{state}"],
                cwd=root,
                env=env,
                stderr=subprocess.STDOUT,
                text=True,
                timeout=90,
            )
        except subprocess.CalledProcessError as e:
            raise ValueError(f"{route} • {state} • {(e.output or '')[-320:]}") from e
        stem, *_ = inspect_log(output, model, route, state)
        with (root / "runs" / f"{stem}.log").open("x") as log:
            log.write(output)
        lines.append(analyse(root, model, start, route, state, stem))
        print(lines[-1], flush=True)
    with path.open("x") as out:
        out.writelines(lines)
    job.update(bilan=path.name, sha256=fresh(path, job["debut_ns"]))
    verify(root, model, job)
