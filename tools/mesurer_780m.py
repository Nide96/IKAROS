#!/usr/bin/env python3
"""Mesures 780M reproductibles. Le mode --analyse ne démarre pas le simulateur."""

import argparse
import csv
import hashlib
import itertools
import math
import re
import subprocess
import time
from pathlib import Path
from statistics import median

if __package__:
    from . import mesurer_sdlgpu as sdl
    from .renderer_check import check_renderer
else:
    import mesurer_sdlgpu as sdl
    from renderer_check import check_renderer

ROOT = Path(__file__).resolve().parents[1]
MODEL = "AMD Radeon 780M Graphics"
ROUTES = {"rivoli": "Paris / Rivoli (IKF1)", "paris": "Paris / Seine (IKP2)"}


def routes_for(mondes, sdl_gpu, medium):
    if type(mondes) is not bool or (mondes and not (sdl_gpu and medium)):
        raise ValueError("--mondes nécessite --sdl-gpu --medium.")
    return sdl.WORLDS if mondes else ROUTES


def activity_summary(report, columns, rows):
    counters = ["cars_near", "vans_near", "holiday_triangles"]
    scene = report.get("Scene activity")
    if scene:
        counters += ["walkers", "birds", "boats"]
    elif "Paris activity" not in report:
        if not set(counters).isdisjoint(columns):
            raise ValueError("Compteurs d’activité sans déclaration dans le rapport")
        return ""
    if columns[-len(counters) :] != counters or len(set(columns)) != len(columns):
        raise ValueError("Colonnes d’activité absentes ou incohérentes")
    cars, vans, decorations = [], [], []
    local = []
    for row in rows:
        values = [row[k] for k in counters]
        if None in row or not all(re.fullmatch(r"[0-9]+", v or "") for v in values):
            raise ValueError(f"Compteur d’activité invalide à l’image {row['frame']}")
        count, large, triangles, *actors = map(int, values)
        if scene == "alpine" and count:
            raise ValueError(
                f"Véhicules routiers inattendus au lac à l’image {row['frame']}"
            )
        if scene:
            local.append(actors)
        if large > count:
            raise ValueError(
                f"Plus de fourgons et minibus que de véhicules à l’image {row['frame']}"
            )
        cars.append(count)
        vans.append(large)
        decorations.append(triangles)
    if report["Map"] == ROUTES["rivoli"]:
        if len(set(zip(cars, vans))) < 2:
            raise ValueError(
                "Aucune variation de la circulation à proximité sur Rivoli"
            )
        if not any(decorations):
            raise ValueError("Décors de Noël absents sur Rivoli")
    summary = (
        f"\n    Véhicules à moins de 150 m   {min(cars)} à {max(cars)}"
        f"   Dont fourgons et minibus   {min(vans)} à {max(vans)}"
        f"   Noël   {min(decorations)} à {max(decorations)} triangles"
    )
    if scene:
        summary += "\n    " + "   ".join(
            f"{name}   {min(values)} à {max(values)}"
            for name, values in zip(("Promeneurs", "Oiseaux", "Bateaux"), zip(*local))
        )
    return summary


def validate_adaptive(rows, report):
    """Check actual sizes, asynchronous uploads and host-side wall times."""
    scales, reflections = [], []
    for row in rows:
        try:
            scale, reflection, direct, staged = (
                int(row[k])
                for k in (
                    "scale_pct",
                    "reflection_pct",
                    "blocks_direct",
                    "blocks_staged",
                )
            )
            record, wait, acquire = (
                float(row[k]) for k in ("record_ms", "wait_ms", "acquire_ms")
            )
        except (KeyError, TypeError, ValueError) as exc:
            raise ValueError("Télémétrie adaptative illisible") from exc
        work = float(row["work_ms"])
        if not (
            (scale, reflection) in ((100, 100), (100, 90), (90, 90))
            and direct >= 0
            and staged in (0, 1)
            and record >= 0
            and wait >= 0
            and acquire >= 0
            and abs(record + wait - work) < 0.0001
            and work + acquire <= float(row["ms"]) + 0.0001
        ):
            raise ValueError(
                f"Télémétrie adaptative incohérente à l’image {row['frame']}"
            )
        scales.append(scale)
        reflections.append(reflection)
    if (
        scales[0] != 100
        or reflections[0] != 100
        or str(min(scales)) != report.get("Render scale min")
        or str(min(reflections)) != report.get("Reflection scale min")
        or str(sum(a != b for a, b in itertools.pairwise(scales)))
        != report.get("Resolution resets")
    ):
        raise ValueError("Échelles de rendu incompatibles avec la trace")
    return (
        f"\n    Échelles minimales • scène {min(scales)} % • reflet {min(reflections)} %"
        f"\n    Blocs • directs {sum(int(r['blocks_direct']) for r in rows)}"
        f" • anticipés {sum(int(r['blocks_staged']) for r in rows)}"
        f"\n    Médianes CPU • avant attente {median(float(r['record_ms']) for r in rows):.2f} ms"
        f" • attente finale {median(float(r['wait_ms']) for r in rows):.2f} ms"
    )


def validate_medium(rows, times, report):
    """Cross-check the measured work, capped intervals and actual weather cycle."""
    work = []
    levels = []
    perth = report.get("Scene activity") == "quay"
    clear = rain_peak = snow_peak = False
    for row, interval in zip(rows, times):
        try:
            cost, rain, snow = (float(row[k]) for k in ("work_ms", "rain", "snow"))
            tier = int(row["quality"])
        except (KeyError, TypeError, ValueError) as exc:
            raise ValueError("Télémétrie du profil Moyen absente ou illisible") from exc
        if not (
            0 < cost <= interval + 0.0001
            and interval >= 1000 / 60 - 0.05
            and 0 <= rain <= 1
            and 0 <= snow <= 1
            and rain * snow == 0
            and (not perth or snow == 0)
            and 0 <= tier <= 2
            and abs(tier - (levels[-1] if levels else 1)) <= 1
        ):
            raise ValueError(f"Télémétrie incohérente à l’image {row['frame']}")
        work.append(cost)
        levels.append(tier)
        clear |= rain + snow == 0
        rain_peak |= rain > 0.99
        snow_peak |= snow > 0.99
    if levels[0] != 1 or not (clear and rain_peak and (perth or snow_peak)):
        raise ValueError("Niveau initial ou cycle de météo incomplet")
    # The last measurement may change the tier for the next (untimed) image.
    changes = sum(a != b for a, b in itertools.pairwise(levels))
    remaining = int(report["Adaptive changes"]) - changes
    valid = [n for n in range(3) if abs(n - levels[-1]) == remaining]
    if not any(
        min(min(levels), n) == int(report["Quality min"])
        and max(max(levels), n) == int(report["Quality max"])
        for n in valid
    ):
        raise ValueError("Ajustements de qualité incompatibles avec la trace")
    return work


def analyse(
    path,
    *,
    requested=False,
    sdl_gpu=False,
    startup=None,
    taa=False,
    medium=False,
    mondes=False,
):
    routes = routes_for(mondes, sdl_gpu, medium)
    if medium and not sdl_gpu:
        raise ValueError("--medium nécessite --sdl-gpu.")
    taa = taa or medium
    report = dict(
        line.split(" = ", 1)
        for line in path.with_suffix(".txt").read_text().splitlines()
        if " = " in line
    )
    if sdl_gpu:
        sdl.check_report(report, MODEL, startup, taa=taa, medium=medium)
    else:
        check_renderer(report["Renderer"], MODEL)
    if report["Map"] not in routes.values():
        raise ValueError(f"{path} · parcours incompatible")
    settings = {
        "Window": "1920 x 1200",
        "Internal": "1920 x 1200",
        "Swap interval": "0",
    }
    if not sdl_gpu:
        settings.update(Profile="2", Lighting="1", Reflection="1920 x 1200", MSAA="4")
    for key, expected in settings.items():
        if report.get(key) != expected:
            raise ValueError(
                f"{path} · {key} doit valoir {expected} pour comparer à la référence"
            )
    with path.with_suffix(".csv").open(newline="") as src:
        reader = csv.DictReader(src)
        rows = list(reader)
    times = [float(row["ms"]) for row in rows]
    if (
        not times
        or len(times) != int(report["Frames"])
        or any(
            int(row["frame"]) != i or not math.isfinite(times[i]) or times[i] <= 0
            for i, row in enumerate(rows)
        )
    ):
        raise ValueError(f"{path} · trames invalides")
    if not (29999.9 <= sum(times) <= 30000.1 + times[-1]):
        raise ValueError(f"{path} · mesure incomplète")
    if requested and not sdl_gpu:
        gpu = [float(row["gl_ms"]) for row in rows]
        if (
            not report.get("Video driver")
            or any(not math.isfinite(t) or t <= 0 for t in gpu)
            or not math.isclose(
                sum(gpu) / len(gpu), float(report["Mean GL ms"]), abs_tol=0.01
            )
            or not math.isclose(max(gpu), float(report["Worst GL ms"]), abs_tol=0.01)
            or any(
                row["lamp_refresh"] not in ("0", "1")
                or int(row["blocks_reused"]) < 0
                or not 0 <= int(row["blocks_warmed"]) <= int(row["blocks_uploaded"])
                for row in rows
            )
        ):
            raise ValueError(f"{path} · chronométrage OpenGL ou compteurs incohérents")
    if not sdl_gpu and "tiles_gpu" in rows[0]:
        for row in rows:
            parts = [
                float(row[k])
                for k in ("geometry_wall_ms", "tiles_wall_ms", "shadows_wall_ms")
            ]
            if (
                not 0 <= int(row["tiles_gpu"]) <= int(row["tiles_prefetched"])
                or any(not math.isfinite(t) or t < 0 for t in parts)
                or not math.isclose(
                    sum(parts),
                    float(row["stream_wall_ms"]),
                    rel_tol=0.00002,
                    abs_tol=0.00001,
                )
            ):
                raise ValueError(
                    f"{path} · répartition du chargement invalide à l’image {row['frame']}"
                )
    ordered = sorted(times)
    worst = ordered[-math.ceil(len(times) / 100) :]
    fps = 1000 * len(times) / sum(times)
    low = 1000 * len(worst) / sum(worst)
    p99 = ordered[int(0.99 * (len(times) - 1))]
    expected_stats = {"Mean FPS": fps, "1% low FPS": low, "p99 ms": p99}
    if sdl_gpu:
        expected_stats["Worst ms"] = ordered[-1]
    for label, value in expected_stats.items():
        if not math.isclose(float(report[label]), value, abs_tol=0.01):
            raise ValueError(f"{path} · CSV et rapport incohérents pour {label}")
    work = validate_medium(rows, times, report) if medium else times
    activity = activity_summary(report, reader.fieldnames, rows) if sdl_gpu else ""
    late = sum(t > 1000 / 60 for t in work)
    label = "travail " if medium else ""
    version = report.get("IKAROS", "version non renseignée")
    driver = report.get("Video driver", "session non renseignée")
    entry = (
        f"{version}   {driver}   "
        f"{path.stem}   {fps:.2f} FPS   1 % bas {low:.2f}   P99 {p99:.2f} ms   "
        f"max {ordered[-1]:.2f} ms   {label}> 16,67 ms {late}/{len(times)}   "
        f"> 33,33 ms {sum(t > 1000 / 30 for t in times)}"
    )
    if sdl_gpu and taa:
        entry += f"\n    TAA actif   {report['Temporal frames']}/{len(times)} trames accumulées"
    if sdl_gpu and "Facade format" in report:
        entry += (
            f"\n    Façades {report['Facade format']} • reliefs {report['Detail format']}"
            f" • blocs réordonnés chargés {report['Reordered blocks']}/{report['Cached blocks']}"
        )
    if medium:
        slow = sum(t > 1000 / 48 for t in times)
        entry += (
            f"\n    Moyen limité à 60 FPS   > 20,83 ms   {slow}/{len(times)}"
            f" ({slow / len(times):.2%} sous 48 FPS)"
            f"   Travail médian {median(work):.2f} ms"
            f"\n    Qualité de {report['Quality min']} à {report['Quality max']}"
            f"   Ajustements {report['Adaptive changes']}"
            f"{activity}"
        )
        tiles = {"tiles_uploaded", "tiles_reused", "tiles_staged"}
        if mondes or not tiles.isdisjoint(rows[0]):
            if not tiles.issubset(rows[0]):
                raise ValueError("Compteurs des dalles incomplets")
            for row in rows:
                uploaded, reused, staged = (
                    int(row[k])
                    for k in ("tiles_uploaded", "tiles_reused", "tiles_staged")
                )
                if not (
                    0 <= uploaded <= 80
                    and 0 <= reused <= 56
                    and uploaded + reused <= 80
                    and staged in (0, 1)
                    and not (staged and (uploaded or reused))
                ):
                    raise ValueError("Compteurs des dalles incohérents")
            entry += f"\n    Dalles réutilisées sur GPU {sum(int(row['tiles_reused']) for row in rows)}"
            entry += f"   Chargées sur place {sum(int(row['tiles_uploaded']) for row in rows)}"
    if sdl_gpu and medium and version in sdl.CAMERA_VERSIONS:
        cameras, camera_digest = sdl.camera_samples(path)
        if report["Optimizations"] == "adaptive":
            if "reflection_pct" not in cameras[0]:
                raise ValueError("Échelle du reflet absente des caméras.")
            entry += validate_adaptive(rows, report)
            entry += f"\n    Vol SHA256 {hashlib.sha256(path.with_suffix('.csv').read_bytes()).hexdigest()}"
        entry += f"\n    Optimisations {report['Optimizations']} • 4 caméras × {sdl.CAMERA_FRAMES} images"
        entry += f"\n    Caméras SHA256 {camera_digest}"
    if not sdl_gpu and "lamp_refresh" in rows[0]:
        updates = [ms for row, ms in zip(rows, times) if int(row["lamp_refresh"])]
        warmed = sum(int(row["blocks_warmed"]) for row in rows)
        reused = sum(int(row["blocks_reused"]) for row in rows)
        entry += (
            f"\n    Lampadaires   {len(updates)} mises à jour   "
            f"{sum(t > 1000 / 60 for t in updates)} au-delà de 16,67 ms"
            f"   Blocs préparés {warmed}   Réutilisés {reused}"
        )
    if report["Map"] == ROUTES["paris"]:
        elapsed = 0.0
        for i, ms in enumerate(times):
            if elapsed >= 20000:
                row = rows[i]
                entry += f"\n    Première image Eiffel, n° {i} à {elapsed / 1000:.3f} s   {ms:.2f} ms"
                if medium and "tiles_reused" in row:
                    entry += f"   Dalles réutilisées {row['tiles_reused']}   Chargées sur place {row['tiles_uploaded']}"
                if not sdl_gpu and "stream_wall_ms" in row:
                    entry += (
                        f"   Chargement et ombres {float(row['stream_wall_ms']):.2f} ms"
                        f"   Blocs {row['blocks_uploaded']}   Dalles prêtes {row['tiles_prefetched']}"
                        f"   Décodées sur place {row['tiles_synchronous']}"
                    )
                    if "blocks_reused" in row:
                        entry += (
                            f"   Blocs réutilisés à la coupure {row['blocks_reused']}"
                        )
                    if "tiles_gpu" in row:
                        entry += (
                            f"\n    Dalles copiées sur GPU {row['tiles_gpu']}"
                            f"   Géométrie {float(row['geometry_wall_ms']):.2f} ms"
                            f"   Textures {float(row['tiles_wall_ms']):.2f} ms"
                            f"   Ombres {float(row['shadows_wall_ms']):.2f} ms"
                        )
                break
            elapsed += ms
    return report["Map"], entry, fps, low, p99


def build(target):
    subprocess.run(
        [
            "cmake",
            "-S",
            ".",
            "-B",
            "build",
            "-G",
            "Ninja",
            "-DCMAKE_BUILD_TYPE=Release",
        ],
        cwd=ROOT,
        check=True,
    )
    subprocess.run(
        ["cmake", "--build", "build", "--target", target], cwd=ROOT, check=True
    )
    return ROOT / "build" / target


def run_sdl(passes, *, taa=False, medium=False, mondes=False):
    routes = routes_for(mondes, True, medium)
    binary = build("ikaros_gpu")
    profile = "Moyen dynamique limité à 60 FPS" if medium else "Sans limite"
    for i in range(passes):
        for route, name in routes.items():
            print(
                f"SDL GPU / Vulkan · {profile} · {name}   {i + 1}/{passes}   Garde la fenêtre au premier plan.",
                flush=True,
            )
            path, startup = sdl.run_one(
                ROOT, binary, route, MODEL, taa=taa, medium=medium
            )
            result = analyse(
                path,
                sdl_gpu=True,
                startup=startup,
                taa=taa,
                medium=medium,
                mondes=mondes,
            )
            if result[0] != name:
                raise ValueError("Parcours Vulkan inattendu")
            print(result[1], flush=True)
            yield result


def run(passes, *, requested=False):
    binary = build("ikaros")
    diagnostic = subprocess.check_output([binary, "--diagnostic"], cwd=ROOT, text=True)
    print(diagnostic, flush=True)
    line = next((s for s in diagnostic.splitlines() if s.startswith("IKAROS ")), "")
    fields = line.split(" • ")
    if len(fields) < 4:
        raise ValueError("Diagnostic OpenGL illisible. Aucun benchmark lancé.")
    check_renderer(fields[2], MODEL)
    for i in range(passes):
        for route, name in ROUTES.items():
            print(
                f"{name}   {i + 1}/{passes}   Garde la fenêtre au premier plan.",
                flush=True,
            )
            out = subprocess.check_output(
                [binary, f"--benchmark-{route}", "2", "100", "1"], cwd=ROOT, text=True
            )
            checks = [
                line.rsplit(" • ", 1)[-1]
                for line in out.splitlines()
                if line.startswith("Contrôle OpenGL • ")
            ]
            if not checks:
                raise ValueError("Aucun contrôle du contexte OpenGL du jeu.")
            for renderer in checks:
                check_renderer(renderer, MODEL)
            found = re.search(r"Rapport • (runs/benchmark-[a-z]+-\d+\.txt)", out)
            if not found:
                raise ValueError("Rapport introuvable")
            result = analyse(ROOT / found[1], requested=requested)
            if result[0] != name:
                raise ValueError("Parcours inattendu")
            print(result[1], flush=True)
            yield result


def format_summary(results, *, sdl_gpu=False, taa=False, medium=False, mondes=False):
    routes = routes_for(mondes, sdl_gpu, medium)
    lines = [
        (
            (
                f"IKAROS · {MODEL} · SDL GPU / Vulkan RADV · 1920 × 1200 · VSync désactivée\n"
                "Rendu expérimental · temps de trame sans chronométrage GPU · protocole distinct d’OpenGL"
            )
            if sdl_gpu
            else f"IKAROS · {MODEL} · 1920 × 1200 · Élevé · Soleil · MSAA 4× · VSync désactivée"
        )
    ]
    if medium:
        activity = "scènes dynamiques" if mondes else "ville dynamique"
        lines.append(
            f"Profil Moyen · {activity} · météo variable · TAA actif · limite à 60 FPS\n"
            "Temps d’attente du limiteur inclus · objectif de 48 à 60 FPS"
        )
    elif taa:
        lines.append("TAA actif pendant les deux parcours chronométrés")
    for route in routes.values():
        runs = [r for r in results if r[0] == route]
        if not runs:
            continue
        lines += ["", route] + [r[1] for r in runs]
        if len(runs) > 1:
            fps, low, p99 = (median(r[i] for r in runs) for i in (2, 3, 4))
            lines.append(
                f"Médianes   {fps:.2f} FPS   1 % bas {low:.2f}   P99 {p99:.2f} ms"
            )
    return "\n".join(lines)


def summary_label(sdl_gpu, medium, mondes=False):
    if mondes:
        return "bilan-sdlgpu-mondes-780m"
    if medium:
        return "bilan-sdlgpu-medium-780m"
    return "bilan-sdlgpu-780m" if sdl_gpu else "bilan-780m"


def sport_flight(job):
    if __package__:
        from . import codex_780m
    else:
        import codex_780m
    return any(job.get(route) for route in codex_780m.SPORT_FLIGHTS)


def verified_summary(job):
    """Relire exclusivement les couples TXT/CSV créés pour cette demande."""
    if sport_flight(job):
        if __package__:
            from . import mesurer_verrieres
        else:
            import mesurer_verrieres
        return mesurer_verrieres.verify(ROOT, MODEL, job)
    if job.get("startup"):
        if __package__:
            from . import mesurer_demarrage
        else:
            import mesurer_demarrage
        return mesurer_demarrage.verify(ROOT, MODEL, job)
    if job.get("validation"):
        if __package__:
            from . import validation_vol
        else:
            import validation_vol
        return validation_vol.verify(ROOT, MODEL, job)
    if job.get("profiles"):
        if __package__:
            from . import mesurer_profils
        else:
            import mesurer_profils
        return mesurer_profils.verify(ROOT, MODEL, job)
    if any(job.get(k) for k in ("pompidou", "coeur", "cite", "rives", "monuments", "chatelet", "marais", "rivedroite", "canal", "galeries", "boulevards", "vivienne", "gares")):
        if __package__:
            from . import mesurer_pompidou
        else:
            import mesurer_pompidou
        return mesurer_pompidou.verify(ROOT, MODEL, job)
    if job.get("freestyle"):
        if __package__:
            from . import mesurer_freestyle
        else:
            import mesurer_freestyle
        return mesurer_freestyle.verify(ROOT, MODEL, job)
    if job.get("acro"):
        if __package__:
            from . import mesurer_acro
        else:
            import mesurer_acro
        return mesurer_acro.verify(ROOT, MODEL, job)
    sdl_gpu = job.get("backend") == "sdlgpu"
    taa = job.get("taa", False)
    medium = job.get("medium", False)
    mondes = job.get("mondes", False)
    routes = routes_for(mondes, sdl_gpu, medium)
    if medium and not (sdl_gpu and taa):
        raise ValueError("Le profil Moyen nécessite SDL GPU et le TAA.")
    prefix = "sdlgpu" if sdl_gpu else "benchmark"
    label = summary_label(sdl_gpu, medium, mondes)
    if not re.fullmatch(rf"{label}-\d+\.txt", job["bilan"]):
        raise ValueError("Nom de bilan invalide.")
    folder = ROOT / "runs"
    path = folder / job["bilan"]
    if path.is_symlink() or path.stat().st_mtime_ns < job["debut_ns"]:
        raise ValueError("Bilan antérieur à la demande ou lien.")
    summary = path.read_text()
    if hashlib.sha256(summary.encode()).hexdigest() != job["sha256"]:
        raise ValueError("Bilan modifié depuis sa création.")
    reports = re.findall(rf"{prefix}-(?:{'|'.join(routes)})-\d+", summary)
    if len(reports) != len(set(reports)) or len(reports) != 2 * job["passes"]:
        raise ValueError("Nombre de rapports incorrect ou rapport dupliqué.")
    results = []
    for stem in reports:
        txt = folder / (stem + ".txt")
        if sdl_gpu:
            sdl.check_files(txt, job["debut_ns"], taa=taa, medium=medium)
        else:
            if int(stem.rsplit("-", 1)[1]) < job["debut_ns"] // 1_000_000:
                raise ValueError("Horodatage antérieur à la demande.")
            for item in (txt, txt.with_suffix(".csv")):
                if item.is_symlink() or item.stat().st_mtime_ns < job["debut_ns"]:
                    raise ValueError(f"Rapport antérieur à la demande ou lien • {item}")
        result = analyse(
            txt, requested=True, sdl_gpu=sdl_gpu, taa=taa, medium=medium, mondes=mondes
        )
        if result[0] != routes[stem.split("-")[1]]:
            raise ValueError("Trajet différent du rapport attendu.")
        results.append(result)
    if any(
        sum(r[0] == name for r in results) != job["passes"] for name in routes.values()
    ):
        raise ValueError("Il manque un trajet.")
    if (
        format_summary(results, sdl_gpu=sdl_gpu, taa=taa, medium=medium, mondes=mondes)
        + "\n"
        != summary
    ):
        raise ValueError("Le bilan ne correspond plus aux mesures.")
    return summary.rstrip()


def measure(passes, job=None, *, sdl_gpu=False, taa=False, medium=False, mondes=False):
    if job is not None:
        if sport_flight(job):
            if __package__:
                from . import mesurer_verrieres
            else:
                import mesurer_verrieres
            return mesurer_verrieres.run(ROOT, MODEL, job)
        if job.get("startup"):
            if __package__:
                from . import mesurer_demarrage
            else:
                import mesurer_demarrage
            return mesurer_demarrage.run(ROOT, MODEL, job, build)
        if job.get("validation"):
            if __package__:
                from . import validation_vol
            else:
                import validation_vol
            return validation_vol.run(ROOT, MODEL, job, build)
        if job.get("profiles"):
            if __package__:
                from . import mesurer_profils
            else:
                import mesurer_profils
            return mesurer_profils.run(ROOT, MODEL, job, build)
        if any(job.get(k) for k in ("pompidou", "coeur", "cite", "rives", "monuments", "chatelet", "marais", "rivedroite", "canal", "galeries", "boulevards", "vivienne", "gares")):
            if __package__:
                from . import mesurer_pompidou
            else:
                import mesurer_pompidou
            return mesurer_pompidou.run(ROOT, MODEL, job, build)
        if job.get("freestyle"):
            if __package__:
                from . import mesurer_freestyle
            else:
                import mesurer_freestyle
            return mesurer_freestyle.run(ROOT, MODEL, job, build)
        if job.get("acro"):
            if __package__:
                from . import mesurer_acro
            else:
                import mesurer_acro
            return mesurer_acro.run(ROOT, MODEL, job, build)
        sdl_gpu = job.get("backend") == "sdlgpu"
        taa = job.get("taa", False)
        medium = job.get("medium", False)
        mondes = job.get("mondes", False)
    routes_for(mondes, sdl_gpu, medium)
    if medium and not sdl_gpu:
        raise ValueError("--medium nécessite --sdl-gpu.")
    taa = taa or medium
    if taa and not sdl_gpu:
        raise ValueError("--taa nécessite --sdl-gpu.")
    results = (
        run_sdl(passes, taa=taa, medium=medium, mondes=mondes)
        if sdl_gpu
        else run(passes, requested=job is not None)
    )
    summary = format_summary(
        list(results), sdl_gpu=sdl_gpu, taa=taa, medium=medium, mondes=mondes
    )
    label = summary_label(sdl_gpu, medium, mondes)
    dest = ROOT / "runs" / f"{label}-{time.time_ns()}.txt"
    with dest.open("x") as out:
        out.write(summary + "\n")
    if job is not None:
        job.update(
            bilan=dest.name, sha256=hashlib.sha256(dest.read_bytes()).hexdigest()
        )
        verified_summary(job)
    print(summary)
    print(dest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--mondes",
        action="store_true",
        help="avec --sdl-gpu --medium, mesurer Perth et le lac alpin au lieu de Paris",
    )
    parser.add_argument(
        "--medium",
        action="store_true",
        help="avec --sdl-gpu, profil Moyen, ville et météo dynamiques, TAA et limite à 60 FPS",
    )
    parser.add_argument(
        "--taa",
        action="store_true",
        help="activer ou analyser le filtre temporel avec --sdl-gpu",
    )
    parser.add_argument(
        "--sdl-gpu", action="store_true", help="mesurer ou analyser SDL GPU / Vulkan"
    )
    args = parser.add_mutually_exclusive_group()
    args.add_argument(
        "--passes",
        type=int,
        default=3,
        choices=range(1, 11),
        help="nombre de passages par circuit, 3 par défaut",
    )
    args.add_argument(
        "--analyse", type=Path, nargs="+", help="rapports TXT ou CSV existants"
    )
    args.add_argument("--demande", help="identifiant unique transmis à la session GPU")
    opt = parser.parse_args()
    if opt.mondes and not (opt.sdl_gpu and opt.medium):
        parser.error("--mondes nécessite --sdl-gpu --medium.")
    if opt.medium and not opt.sdl_gpu:
        parser.error("--medium nécessite --sdl-gpu.")
    if opt.taa and not opt.sdl_gpu:
        parser.error("--taa nécessite --sdl-gpu.")
    if opt.demande is not None and opt.sdl_gpu:
        parser.error("Le moteur graphique est fixé par la demande.")
    profile = {
        "sdl_gpu": opt.sdl_gpu,
        "taa": opt.taa,
        "medium": opt.medium,
        "mondes": opt.mondes,
    }
    if opt.analyse:
        results = [analyse(p, **profile) for p in opt.analyse]
        print(format_summary(results, **profile))
        return
    if __package__:
        from . import codex_780m
    else:
        import codex_780m

    try:
        if opt.demande is not None:
            with (
                codex_780m.measurement(opt.demande) as job,
                codex_780m.lock("gpu", wait=False),
            ):
                measure(job["passes"], job)
        else:
            with codex_780m.lock("gpu", wait=False):
                measure(opt.passes, **profile)
    except BlockingIOError as exc:
        raise ValueError("Un benchmark 780M est déjà en cours.") from exc


if __name__ == "__main__":
    try:
        main()
    except (OSError, KeyError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"Contrôle interrompu · {error}") from error
