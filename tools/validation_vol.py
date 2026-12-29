"""Validation locale IKAROS. Un vol continu par parcours ou tournage des aperçus hors écran."""

import csv
import hashlib
import json
import math
import re
import shutil
import subprocess
import time

if __package__:
    from . import mesurer_sdlgpu as sdl
    from .mesurer_profils import fresh
else:
    import mesurer_sdlgpu as sdl
    from mesurer_profils import fresh

# Lighting, weather, roll, flip, moving sample time and associated city races.
ROUTES = {
    "rivoli": (2, 2, 44, 91, 14, ("rivoli", "grandcerf", "bourg", "vivienne", "colbert", "vero", "ventre-sport", "sentier-sport", "tuileries-sport", "cathedrale-sport")),
    "seine": (1, 0, 60, 77, 5, ("iena",)),
    "montmartre": (1, 0, 35, 82, 9, ("etoile", "panoramas", "jouffroy", "verdeau", "brady", "caire", "prado", "verrieres-sport")),
    "perth": (2, 1, 32, 60, 7, ("quay", "swan")),
    "lac": (1, 0, 31, 86, 6, ()),
}
WATER = {"seine", "perth", "lac"}
SITES = {"paris": 55, "perth": 6, "lac": 2}
FIXED = {
    "API": "vulkan",
    "TAA": "1",
    "MSAA": "4",
    "Traffic": "1",
}
SECOND = 1_000_000_000


def rows(path):
    with path.open(newline="") as file:
        yield from csv.DictReader(file)


def require(ok, label):
    if not ok:
        raise ValueError(f"Contrôle IKAROS invalide • {label}")


def data(path, expected, model, device):
    entries = [line.split(" = ", 1) for line in path.read_text().splitlines()]
    report = dict(entries)
    require(len(report) == len(entries), path.name)
    for k, v in {**FIXED, **expected}.items():
        require(report.get(k) == str(v), f"{path.name} • {k}")
    gpu = sdl.device(
        report["Video driver"], report["Renderer"], report["Driver"], model
    )
    require(device is None or gpu == device, "périphérique différent du démarrage")
    return report, gpu


def flight_rows(path, trace, route, report):
    times, elapsed, distance = [], 0, 0.0
    last, max_people, max_cars, first = None, 0, 0, None
    inversions = [False, False]
    for n, (r, t) in enumerate(zip(rows(path), rows(trace), strict=True)):
        tick = int(r["tick"])
        ns = int(r["ns"])
        require(
            int(r["frame"]) == n == int(t["frame"])
            and t["view"] == route
            and tick == min(57600, elapsed * 480 // SECOND)
            and ns > 0
            and (n == 0 or elapsed - times[-1] < 120 * SECOND),
            f"{route} • horloge à l’image {n}",
        )
        require(
            tuple(
                int(r[k])
                for k in (
                    "scale",
                    "mirror",
                    "width",
                    "height",
                    "mirror_w",
                    "mirror_h",
                    "shadow",
                )
            )
            == (110, 110, 2112, 1320, 2112, 1320, 3072),
            f"{route} • résolution à l’image {n}",
        )
        p = tuple(float(r[k]) for k in "xyz")
        speed, up = float(r["speed"]), float(r["up"])
        require(
            all(math.isfinite(x) for x in p)
            and 0 <= speed < 80
            and -1 <= up <= 1
            and all(int(r[k]) >= 0 for k in ("uploaded", "walkers", "cars", "trains")),
            "pose",
        )
        if last is not None:
            segment = math.dist(p, last)
            require(
                segment <= 80 * (times[-1] / SECOND + 1 / 480) + 1e-5,
                "saut de position",
            )
            distance += segment
        last = p
        for i, second in enumerate(ROUTES[route][2:4]):
            inversions[i] |= second <= tick / 480 < second + 1.2 and up < -0.5
        now = int(t["monotonic_ns"])
        if first is None:
            first = now
        require(
            abs(now - first - elapsed) < 100_000_000
            and now >= first
            and int(t["route_ns"]) >= 0
            and int(t["wait_ns"]) >= 0
            and int(t["near_updated"]) in (0, 1),
            "chronologie CPU",
        )
        max_people = max(max_people, int(r["walkers"]))
        max_cars = max(max_cars, int(r["cars"]))
        elapsed += ns
        times.append(ns)
    require(
        times
        and len(times) == int(report["Frames"])
        and elapsed == int(report["Duration ns"])
        and tick == 57600
        and elapsed >= 120 * SECOND
        and all(inversions)
        and abs(distance - float(report["Distance m"])) < 5
        and distance > 800,
        f"{route} • vol incomplet",
    )
    sorted_ns = sorted(times)
    p99 = sorted_ns[math.ceil(0.99 * len(times)) - 1]
    worst = times.index(sorted_ns[-1])
    gfx = ""
    if "GFX ns" in report:
        busy = int(report["GFX ns"])
        require(0 < busy <= elapsed, "file graphique")
        gfx = f" • file graphique {100 * busy / elapsed:.1f} %"
    return (
        f"{len(times)} images en {elapsed / SECOND:.3f} s • {len(times) * SECOND / elapsed:.2f} i/s"
        f" • P99 {p99 / 1e6:.2f} ms • maximum {sorted_ns[-1] / 1e6:.2f} ms à {sum(times[:worst]) / SECOND:.2f} s\n"
        f"{sum(x > 20000000 for x in times)} images > 20 ms • "
        f"{sum(x > 20830000 for x in times)} > 20,83 ms • "
        f"{sum(x > 33333333 for x in times)} > 33,33 ms{gfx}\n"
        f"{distance:.1f} m • tonneau et flip • pics de {max_people} piétons, {max_cars} voitures"
    )


def motion(path, route):
    points, jumps, error, detail = 0, 0, 0.0, 0.0
    records = list(rows(path))
    require(len(records) == 30, "durée de l’échantillon en mouvement")
    for n, r in enumerate(records):
        count, tails = int(r["points"]), int(r["jumps16"])
        require(
            int(r["tick"]) == ROUTES[route][4] * 480 + 8 * (n + 2)
            and 0 <= tails <= count <= 2112 * 1320 // 16
            and 0 <= float(r["residual"]) <= 511 * count
            and 0 <= float(r["detail"]) <= 255 * count
            and 0 <= float(r["travel"]) <= 33 * count,
            "suivi des points visibles",
        )
        error += float(r["residual"])
        detail += float(r["detail"])
        points += count
        jumps += tails
    require(points > 0, "pas de point suivi")
    return (
        f"Géométrie • {points} échantillons • résidu {error / points:.3f} • "
        f"{100 * jumps / points:.3f} % > 16 • détail {detail / points:.3f}"
    )


def water(path):
    records = list(rows(path))
    require(len(records) == 59, "durée de l’échantillon d’eau")
    for n, r in enumerate(records, 2):
        require(
            r["profile"] == "extreme110"
            and int(r["frame"]) == n
            and int(r["pixels"]) == 162000
            and 0 <= float(r["delta"]) <= 255
            and 0 <= float(r["second"]) <= 510
            and 0 <= int(r["jumps16"]) <= 162000,
            "zone d’eau",
        )
    return (
        f"Zone d’eau • résidu {sum(float(r['second']) for r in records) / 59:.4f} • "
        f"{100 * sum(int(r['jumps16']) for r in records) / (59 * 162000):.4f} % > 16"
    )


def local_light(route):
    if route == "perth":
        return "quay", 149 * 27 * 73 * 24
    if route == "lac":
        return "chalet", 111 * 29 * 95 * 24
    marais = 57 * 15 * 25 + 33 * 17 * 37 + 37 * 19 * 57 + 159 * 17 * 25 + 29 * 17 * 125
    passages = (
        55 * 17 * 27 + 29 * 21 * 63 + 89 * 15 * 125
        + 51 * 15 * 21 + 23 * 17 * 201 + 75 * 15 * 21
    )
    zones = (
        "rivoli,halles,bretagne,thorigny,sevigne,rosiers,sully,"
        "sens,beauvais,village,eginhard,morland,megisserie,forum,galeries,louvre,boulevards,vivienne,brady,vendomecour,caire,vero,prado"
    )
    return zones, (401 * 25 * 33 + 65 * 21 * 57 + marais + passages + 59 * 17 * 109 + 353 * 25 * 29 + 49 * 17 * 31 + 701 * 33 * 39 + 175 * 23 * 137 + 245 * 23 * 31 + 153 * 27 * 35 + 319 * 21 * 97 + 191 * 21 * 25 + 111 * 21 * 101) * 24


def visual_checks(root, start, route, stem, sums):
    base = root / "runs" / stem
    labels = ["fpv", "tonneau", "flip"]
    labels.extend(f"{c}-v1-{i}" for c in ROUTES[route][-1] for i in range(3))
    photos = [
        fresh(root / "captures" / f"{stem}-{label}.png", start) for label in labels
    ]
    require(len(set(photos)) == len(photos), "captures dupliquées")
    sums.extend(photos)
    results = [motion(base.with_name(stem + "-mouvement.csv"), route)]
    if route in WATER:
        waves = base.with_name(stem + "-eau.csv")
        sums.append(fresh(waves, start))
        results.append(water(waves))
    return results


def analyse(root, model, start, route, stem, device=None):
    require(
        route in ROUTES and re.fullmatch(rf"endurance-{route}-[0-9]{{13}}", stem),
        "nom du vol",
    )
    light, weather, *_ = ROUTES[route]
    zones, size = local_light(route)
    base = root / "runs" / stem
    path = base.with_suffix(".txt")
    table = base.with_suffix(".csv")
    trace = base.with_name(stem + "-trace.csv")
    moving = base.with_name(stem + "-mouvement.csv")
    sums = [fresh(item, start) for item in (path, table, trace, moving)]
    report, gpu = data(
        path,
        {
            "IKAROS": "endurance-1",
            "Route": route,
            "Present": "immediate",
            "Viewport": "1920x1200",
            "Limiter ns": 0,
            "HUD": 1,
            "Local light zones": zones,
            "Local light bytes": size,
            "Fullscreen": 1,
            "Ticks": 57600,
            "Mode": "ACRO",
            "Physics Hz": 480,
            "Wind": 1,
            "Light": light,
            "Weather": weather,
        },
        model,
        device,
    )
    require(
        min(int(report[k]) for k in ("Roll ticks", "Flip ticks")) >= 30, "inversions"
    )
    results = [flight_rows(table, trace, route, report)]
    results.extend(visual_checks(root, start, route, stem, sums))
    return (
        "\n".join(
            [
                stem,
                " • ".join(gpu)
                + " • Vulkan • Extrême 110 % • FPV 480 Hz • sans limiteur",
                hashlib.sha256("".join(sums).encode()).hexdigest(),
                *results,
            ]
        )
        + "\n"
    )


def workload(kind, quartiers=False):
    if quartiers:
        require(kind == "apercus", "les quartiers nécessitent les aperçus")
        return "quartiers", ("paris",), quarter_previews, 2
    if kind == "vols":
        return "endurance", ROUTES, analyse, 4
    if kind == "apercus":
        return "apercus", SITES, previews, 2
    if kind == "inspection":
        return "inspection", ROUTES, inspection, 2
    raise ValueError("Campagne inconnue")


def verify(root, model, job):
    prefix, routes, read, _ = workload(job["validation"], job.get("quartiers", False))
    name = f"bilan-{prefix}-780m-{job['id']}.txt"
    path = root / "runs" / name
    start = job["debut_ns"]
    require(
        job["bilan"] == name and fresh(path, start) == job["sha256"], "bilan modifié"
    )
    text = path.read_text()
    stems = re.findall(rf"^{prefix}-[a-z]+-[0-9]{{13}}$", text, re.MULTILINE)
    require(
        len(stems) == len(routes)
        and text
        == "".join(
            read(root, model, start, route, stem)
            for route, stem in zip(routes, stems, strict=True)
        ),
        "pièces justificatives modifiées",
    )
    return text.rstrip()


def run(root, model, job, build):
    require(
        job.get("backend") == "sdlgpu"
        and job["passes"] == 1
        and job.get("taa")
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
            )
        ),
        "demande de validation",
    )
    prefix, routes, read, count = workload(job["validation"], job.get("quartiers", False))
    if prefix == "inspection" and not all(
        shutil.which(x) for x in ("ffmpeg", "ffprobe")
    ):
        raise ValueError("Le contrôle vidéo hors écran nécessite FFmpeg et FFprobe.")
    target = build("ikaros_gpu")
    path = root / "runs" / f"bilan-{prefix}-780m-{job['id']}.txt"
    lines = []
    for route in routes:
        print(f"{prefix} • {route}", flush=True)
        start = time.time_ns()
        try:
            output = subprocess.check_output(
                [target, f"--{prefix}-{route}"],
                cwd=root,
                stderr=subprocess.STDOUT,
                text=True,
            )
        except subprocess.CalledProcessError as e:
            raise ValueError(f"{route} • {(e.output or '')[-320:]}") from e
        checks = [
            line.split(" • ")[1:]
            for line in output.splitlines()
            if line.startswith(("Contrôle Vulkan • ", "Vulkan check • "))
        ]
        require(
            len(checks) == count
            and len(checks[0]) == 3
            and all(c == checks[0] for c in checks),
            "périphérique de début ou de fin",
        )
        device = sdl.device(*checks[0], model)
        names = re.findall(
            r"^Rapport • runs/([a-z]+-[a-z]+-[0-9]{13})\.txt$", output, re.MULTILINE
        )
        require(
            len(names) == 1 and int(names[0].split("-")[-1]) >= start // 1_000_000,
            "rapport antérieur ou ambigu",
        )
        lines.append(read(root, model, start, route, names[0], device))
        print(lines[-1], flush=True)
    with path.open("x") as f:
        f.writelines(lines)
    job.update(bilan=path.name, sha256=fresh(path, job["debut_ns"]))


def clip_frames(path, city, index):
    import struct

    blob = path.read_bytes()
    signature = struct.pack(
        "<4s5BHH3x", b"IKCL", 1, tuple(SITES).index(city), index, 60, 20, 480, 300
    )
    require(blob[:16] == signature, f"{path.name} • départ incorrect")
    pos = 16
    unique = set()
    for _ in range(60):
        length = int.from_bytes(blob[pos : pos + 4], "little")
        require(4 <= length <= 288000, f"{path.name} • taille d’image")
        jpeg = blob[pos + 4 : pos + 4 + length]
        pos += 4 + length
        require(
            len(jpeg) == length
            and jpeg[:2] == b"\xff\xd8"
            and jpeg[-2:] == b"\xff\xd9"
            and b"\xff\xc0\x00\x11\x08\x01\x2c\x01\xe0\x03" in jpeg,
            f"{path.name} • image JPEG incomplète",
        )
        unique.add(hashlib.sha256(jpeg).digest())
        yield jpeg
    require(
        pos == len(blob) and len(unique) == 60,
        f"{path.name} • rafale incomplète ou figée",
    )


def quarter_previews(root, model, start, route, stem, device=None):
    return previews(root, model, start, route, stem, device, quartiers=True)


def previews(root, model, start, route, stem, device=None, *, quartiers=False):
    prefix = "quartiers" if quartiers else "apercus"
    sites = (53, 54) if quartiers else range(SITES.get(route, 0))
    require(not quartiers or route == "paris", "quartiers de Paris")
    require(
        route in SITES and re.fullmatch(rf"{prefix}-{route}-[0-9]{{13}}", stem),
        "nom des aperçus",
    )
    path = root / "runs" / (stem + ".txt")
    folder = root / "captures" / stem
    require(folder.is_dir() and not folder.is_symlink(), "dossier des aperçus")
    sums = [fresh(path, start)]
    zones, light_bytes = local_light(route)
    _, gpu = data(
        path,
        {
            "IKAROS": "apercus-1",
            "Map": route,
            "Present": "offscreen",
            "Viewport": "1920x1200",
            "Internal": "2112x1320",
            "Fullscreen": 0,
            "Frames": 60,
            "FPS": 20,
            "Sites": len(sites),
            "Local light zones": zones,
            "Local light bytes": light_bytes,
        },
        model,
        device,
    )
    size = 0
    for i in sites:
        clip = folder / f"{route}-{i + 1:02}.ikclip"
        sums.append(fresh(clip, start))
        size += clip.stat().st_size
        require(sum(1 for _ in clip_frames(clip, route, i)) == 60, "durée de l’aperçu")
    if quartiers:
        views = (root / "src/gpu/quarter_views.txt").read_text().splitlines()
        names = [row.split()[0] for row in views if row.strip()]
        require(len(names) == len(set(names)) and any(name.startswith("verre-") for name in names),
                "cadrages de contrôle")
        for name in names:
            require(re.fullmatch(r"[a-z0-9-]+", name), "identifiant de cadrage")
            sums.append(fresh(folder / f"{name}.png", start))
            if name.startswith("verre-"):
                for method in ("mask", "blend"):
                    series = [fresh(folder / f"{name}-{method}-{i}.png", start) for i in range(16)]
                    require(len(set(series)) == 16, "rotation interrompue")
                    sums.extend(series)
    elif route == "paris":
        for name in ("panorama", "eiffel", "maine", "tertre", "terrasse", "sacre"):
            sums.append(fresh(folder / f"{name}.png", start))
        # Two instants in the same store must show a change of pose. The
        # remaining close-ups cover the other bays, upper walk and five lots.
        extra = (
            "forum-patio", "forum-livres", "forum-livres-suite", "forum-mode",
            "forum-rayons", "forum-sud", "forum-pont", "nord-montmartre",
            "nord-mandar", "nord-montorgueil", "nord-reaumur", "nord-faubourg",
            "sentier-marche", "sentier-portique", "sentier-metro", "sentier-montmartre",
            "sentier-bachaumont", "sentier-rex", "sentier-escargot", "sentier-stohrer",
            "culture-egypte", "culture-ici", "culture-delamain", "culture-shakespeare",
            "culture-varietes", "culture-boulevard",
            "cerf-dussoubs", "cerf-nef", "cerf-pont", "cerf-labo",
            "cerf-verriere", "cerf-saint-denis", "bourg-saint-denis", "bourg-nef",
            "bourg-horloge", "bourg-verriere", "bourg-palestro", "louvre-parvis",
            "louvre-terrasses", "louvre-bas", "turbigo-chevet", "turbigo-marches",
            "montmartre-florida", "montmartre-debut", "montmartre-virage",
            "panoramas-saint-marc", "panoramas-varietes", "panoramas-stern", "panoramas-nef",
            "panoramas-verriere", "panoramas-montmartre", "jouffroy-montmartre", "jouffroy-nef",
            "jouffroy-cannes", "jouffroy-chopin", "jouffroy-marches", "jouffroy-descente",
            "jouffroy-livres", "jouffroy-nord", "jouffroy-verriere", "jouffroy-bateliere",
            "verdeau-bateliere", "verdeau-nef", "verdeau-farfouille", "verdeau-verriere",
            "verdeau-faubourg",
            "vivienne-petits", "vivienne-nef", "vivienne-verriere", "vivienne-banque",
            "vivienne-legrand", "vivienne-jonction", "vivienne-marches", "vivienne-jousseaume",
            "vivienne-ouest", "vivienne-rue", "colbert-petits", "colbert-nef",
            "colbert-rotonde", "colbert-coupole", "colbert-ciel", "colbert-ouest",
            "colbert-rue",
            "brady-portail",
            "brady-velan",
            "brady-nef",
            "brady-haut",
            "brady-verriere",
            "brady-strasbourg",
            "brady-est",
            "brady-porche",
            "alsace-est",
            "alsace-haut",
            "royal-valois",
            "royal-jardin",
            "royal-chartres",
            "foy-lune",
            "foy-porte",
            "foy-escalier",
            "vendome-republique",
            "vendome-escalier",
            "vendome-nef",
            "vendome-courbe",
            "quartier-terrasse",
            "quartier-tremie",
            "quartier-allee",
            "quartier-port",
            "quartier-tranchee",
            "quartier-panomont",
            "quartier-panovar",
            "quartier-panocroix",
            "quartier-panosaint",
            "quartier-maure",
            "quartier-ancre",
            "quartier-veneur",
            "quartier-biches",
            "quartier-peps",
            "quartier-poesie",
            "quartier-haendel",
            "quartier-haendel-haut",
            "quartier-leon",
            "quartier-fenelon",
            "quartier-bossuet",
            "quartier-goublier",
            "quartier-industrie",
            "quartier-dubail",
            "quartier-magenta",
            "quartier-avenue",
            "seuil-montmartre", "seuil-ancre",
            "caire-hathor",
            "caire-entree",
            "caire-bifurcation",
            "caire-tissus",
            "caire-foy",
            "caire-retour",
            "caire-verre",
            "caire-toits",
            "caire-denis",
            "port-royal",
            "port-royalback",
            "port-arts",
            "port-artsback",
            "port-artstop",
            "parvis-lescot2",
            "parvis-rivenord",
            "parvis-rivesud",
            "parvis-riveest",
            "parvis-hallebout",
            "place-raoul",
            "place-arcades",
            "place-metal",
            "place-marches",
            "place-raoulhaut",
            "place-rodhain", "place-stairswall",
            "marcel-angle",
            "marcel-fork",
            "marcel-retour",
            "marcel-traversee",
            "marcel-nord",
            "marcel-haut",
            "centre-navarre",
            "centre-navnord",
            "centre-innocents",
            "centre-fontaine",
            "pavillons-entree",
            "pavillons-sortie",
            "beaujolais-entree",
            "beaujolais-sortie",
            "rive-sud",
            "rive-nord",
            "rive-tunnel",
            "rive-aerial",
            "rive-carrousel",
            "rive-culee",
            "rive-marche",
            "rive-jardin",
            "tissu-ponceau-portail",
            "tissu-ponceau-jour",
            "tissu-montmartre",
            "tissu-lemoine",
            "tissu-maure",
            "tissu-archives",
            "tissu-trinite",
            "tissu-impasse",
            "tissu-cour",
            "tissu-ponceau-est",
            "tissu-ponceau-haut",
            "tissu-ponceau-aerien",
            "garex-wauxhall",
            "garex-ecuries",
            "garex-jammes",
            "garex-taylor",
            "garex-boutron",
            "garex-martin",
            "vero-bouloi",
            "vero-damier",
            "vero-plafond",
            "vero-arts",
            "vero-reverse",
            "vero-rousseau",
            "vero-verre",
            "vero-toits",
            "bouloi-rue",
            "vero-luthier",
            "vero-portail",
            "palais-potier",
            "palais-potiercour",
            "palais-potierjardin",
            "palais-perron",
            "palais-nemours",
            "palais-theatre",
            "palais-theatred",
            "prado-boulevard",
            "prado-galerie",
            "prado-consoles",
            "prado-rotonde",
            "prado-coupole",
            "prado-ouest",
            "prado-retour",
            "prado-faubourg",
            "prado-toits",
            "prado-sud",
            "prado-laverie",
            "prado-filao",
            "prado-imposte",
            "jacobins-sud",
            "jacobins-nord",
            "jacobins-axe",
            "jacobins-verre",
            "jacobins-retour",
            "jacobins-toits",
            "jacobins-front",
            "dauphine-henri",
            "dauphine-sud",
            "dauphine-nord",
            "dauphine-haut",
            "village-cour",
            "hongrie-est",
            "opportune-nord",
            "quentin",
            "opportune-distant",
            "opportune-arches",
            "village-devant",
            "village-entree",
            "hongrie-cour",
            "nordx-liszt",
            "nordx-maubeuge",
            "nordx-est",
            "nordx-canal",
            "nordx-nordhaut",
            "nordx-esthaut",
            "nordx-norddessous",
            "nordx-jaures",
            "nordx-fenelonbas",
            "nordx-bossuetbas",
            "nord-chateau", "canal-arletty", "canal-porte", "canal-valmy",
            "canal-jemmapes", "canal-recollets", "canal-combat", "canal-pacome", "canal-louis-blanc",
            "canal-temple", "canal-vitrine", "canal-cadet", "canal-martyrs", "canal-richer",
        )
        extra += tuple(
            f"{course}-v1-{state}"
            for course in ("grandcerf", "bourg", "panoramas", "jouffroy", "verdeau", "vivienne", "colbert", "brady", "caire", "vero", "prado")
            for state in range(3)
        )
        details = [fresh(folder / f"{name}.png", start) for name in extra]
        require(len(set(details)) == len(extra), "vues de détail dupliquées")
        sums.extend(details)
        views = folder / "lieux.csv"
        sums.append(fresh(views, start))
        with (root / "tools/paris-200.csv").open(newline="") as src:
            ids = [p["id"] for p in csv.DictReader(src, delimiter=";")]
        require(
            len(ids) == len(set(ids)) == 200 and ids == [r["id"] for r in rows(views)],
            "couverture du catalogue parisien",
        )
        proofs = [fresh(folder / f"zone-{i + 1}.png", start) for i in range(len(ids))]
        require(len(set(proofs)) == 200, "vues de contrôle dupliquées")
        sums.extend(proofs)
    return (
        "\n".join(
            [
                stem,
                " • ".join(gpu) + " • Vulkan • Extrême 110 % • hors écran",
                hashlib.sha256("".join(sums).encode()).hexdigest(),
                f"{len(sites)} séquences de 60 images • 480 × 300 • 3 s • {size} octets",
            ]
        )
        + "\n"
    )


def check_stream(streams):
    require(len(streams) == 1, "un flux vidéo sans piste audio attendu")
    video = streams[0]
    require(
        video.get("codec_type") == "video"
        and video.get("codec_name") == "h264"
        and video.get("width") == 1920
        and video.get("height") == 1200
        and video.get("pix_fmt") == "yuv420p"
        and video.get("r_frame_rate") == "30/1"
        and video.get("avg_frame_rate") == "30/1"
        and video.get("nb_frames") == "3600"
        and abs(float(video.get("duration", -1)) - 120) < 0.001,
        "vidéo de contrôle incomplète",
    )


def inspect_movie(path, start):
    require(
        not path.is_symlink() and path.is_file() and path.stat().st_mtime_ns >= start,
        "film absent ou antérieur",
    )
    info = subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_streams", "-of", "json", path]
    )
    check_stream(json.loads(info)["streams"])
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def inspect_poses(table, route, metres):
    # Fixed simulated timestamps only. There is deliberately no CPU or GPU clock.
    points = 0
    distance = 0.0
    previous = None
    inversions = [False, False]
    for i, row in enumerate(rows(table)):
        tick = int(row["tick"])
        require(int(row["frame"]) == i and tick == i * 16, "séquence des poses")
        current = tuple(float(row[k]) for k in "xyz")
        speed, up = float(row["speed"]), float(row["up"])
        require(
            all(math.isfinite(x) for x in current)
            and 0 <= speed < 80
            and -1 <= up <= 1
            and all(int(row[k]) >= 0 for k in ("walkers", "cars", "trains")),
            "pose visuelle incorrecte",
        )
        if previous is not None:
            segment = math.dist(current, previous)
            require(segment <= 80 / 30, "saut de position")
            distance += segment
        previous = current
        for j, second in enumerate(ROUTES[route][2:4]):
            inversions[j] |= second <= tick / 480 < second + 1.2 and up < -0.5
        points += 1
    require(
        points == 3600
        and all(inversions)
        and distance > 800
        and abs(metres - distance) < 5,
        "vol de contrôle incomplet",
    )


def inspection(root, model, start, route, stem, device=None):
    require(
        route in ROUTES and re.fullmatch(rf"inspection-{route}-[0-9]{{13}}", stem),
        "nom du contrôle visuel",
    )
    light, weather, *_ = ROUTES[route]
    zones, size = local_light(route)
    base = root / "runs" / stem
    path = base.with_suffix(".txt")
    table = base.with_suffix(".csv")
    moving = base.with_name(stem + "-mouvement.csv")
    sums = [fresh(item, start) for item in (path, table, moving)]
    report, gpu = data(
        path,
        {
            "IKAROS": "inspection-1",
            "Route": route,
            "Present": "offscreen",
            "Fullscreen": 0,
            "Viewport": "1920x1200",
            "Internal": "2112x1320",
            "Mirror": "2112x1320",
            "Shadow": 3072,
            "Video Hz": 30,
            "Frames": 3600,
            "Ticks": 57600,
            "Mode": "ACRO",
            "Physics Hz": 480,
            "Wind": 1,
            "Light": light,
            "Weather": weather,
            "Local light zones": zones,
            "Local light bytes": size,
        },
        model,
        device,
    )
    require(
        not any(k in report for k in ("Duration ns", "GFX ns", "FPS", "Limiter ns")),
        "mesure temporelle interdite lors de ce contrôle visuel",
    )
    metres = float(report["Distance m"])
    inspect_poses(table, route, metres)
    sums.append(inspect_movie(root / "captures" / (stem + ".mp4"), start))
    checks = visual_checks(root, start, route, stem, sums)
    return (
        "\n".join(
            [
                stem,
                " • ".join(gpu)
                + " • Vulkan • Extrême 110 % • contrôle visuel hors écran",
                hashlib.sha256("".join(sums).encode()).hexdigest(),
                f"{metres:.1f} m • 57 600 pas de physique • tonneau et flip • 3 600 vues sans chronométrage",
                *checks,
            ]
        )
        + "\n"
    )
