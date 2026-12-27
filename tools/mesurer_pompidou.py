"""One verified Paris district flight requested through the ThinkPad relay."""

import hashlib
import re
import subprocess
import time
from typing import NamedTuple

if __package__:
    from . import mesurer_sdlgpu as sdl
    from . import verifier_halles as course
    from .mesurer_acro import fresh
else:
    import mesurer_sdlgpu as sdl
    import verifier_halles as course
    from mesurer_acro import fresh


class District(NamedTuple):
    code: str
    label: str
    seconds: int
    presentation: str
    balanced: bool = False

    @property
    def tour(self):
        return self.presentation == "visite"

    @property
    def texture(self):
        return self.presentation == "texture"

    @property
    def arguments(self):
        if self.balanced:
            return [f"--chrono-{self.code}", "--balanced"]
        if self.code in ("boulevards", "vivienne", "gares"):
            return [f"--visite-{self.code}" if self.tour else f"--chrono-{self.code}"]
        if self.code == "galeries":
            return ["--visite-passages" if self.tour else "--chrono-passages"]
        if self.tour:
            return [f"--visite-{self.code}"]
        return [f"--benchmark-{self.code}"] + (["--offscreen"] if self.texture else [])


def profile(job):
    balanced = job.get("balanced", False)
    if not (
        type(balanced) is bool
        and (not balanced or any(job.get(c) == "chrono" for c in ("gares", "boulevards")))
        and job.get("backend") == "sdlgpu"
        and type(job.get("passes")) is int
        and job["passes"] == 1
        and job.get("medium", False) is ("canal" not in job and "galeries" not in job and "boulevards" not in job and "vivienne" not in job and "gares" not in job)
        and job.get("taa") is True
        and re.fullmatch("[0-9a-f]{24}", job["id"])
        and not any(
            job.get(k) for k in ("offscreen", "acro", "mondes", "record", "freestyle")
        )
    ):
        raise ValueError("Profil de vol incompatible")
    districts = (
        ("rivedroite", "Rive droite", 326),
        ("marais", "Le Marais", 240),
        ("canal", "Canal Saint-Martin", 120),
        ("gares", "Cinq gares", 90),
        ("vivienne", "Vivienne et Colbert", 166),
        ("boulevards", "Panoramas, Jouffroy et Verdeau", 192),
        ("galeries", "Grand-Cerf et Bourg-l’Abbé", 96),
        ("chatelet", "Les Halles et Châtelet", 120),
        ("monuments", "Grand tour de Paris", 690),
        ("coeur", "Cœur de Paris", 230),
        ("cite", "Cité, Bourse et République", 255),
        ("rives", "Luxembourg, Saint-Michel, Auxerrois et Palais-Royal", 295),
    )
    if sum(code in job for code, _, _ in districts) > 1:
        raise ValueError("Plusieurs trajets demandés")
    for code, label, seconds in districts:
        if code not in job:
            continue
        if (
            job.get("pompidou")
            or job.get("visite")
            or (code == "gares" and job[code] != "chrono")
            or (code in ("vivienne", "boulevards", "galeries") and job[code] == "rendu")
            or (job[code] not in ("rendu", "visite") and not (code in ("canal", "galeries", "boulevards", "vivienne", "gares") and job[code] == "chrono"))
        ):
            raise ValueError(f"Profil {label} incompatible")
        presentation = {"rendu": "texture", "visite": "visite", "chrono": "ecran"}
        return District(code, label, seconds, "equilibre" if balanced else presentation[job[code]], balanced)
    if job.get("pompidou") is not True or type(job.get("visite", False)) is not bool:
        raise ValueError("Profil Pompidou incompatible")
    return District(
        "pompidou", "Centre Pompidou", 90, "visite" if job.get("visite") else "ecran"
    )


def startup_device(output, model):
    # Display::init, start of the timed interval, then after the final
    # device wait. These are the game's active VkPhysicalDevice checks.
    checks = [
        line.split(" • ")[1:]
        for line in output.splitlines()
        if line.startswith("Contrôle Vulkan • ")
    ]
    if (
        len(checks) != 3
        or len(checks[0]) != 3
        or not (checks[0] == checks[1] == checks[2])
    ):
        raise ValueError("Périphérique Vulkan absent ou instable")
    return sdl.device(*checks[0], model)


def summary(root, model, job, stem, startup=None):
    district = profile(job)
    ns = job["debut_ns"]
    tour = district.tour
    if (
        not re.fullmatch(f"{district.code}-{district.presentation}-[0-9]+", stem)
        or int(stem.rpartition("-")[2]) < ns // 1_000_000
    ):
        raise ValueError("Nom ou date de vol invalide")
    folder = root / "runs"
    reference = folder / f"reference-{district.code}-{job['id']}.csv"
    report = folder / (stem + ".txt")
    devices = folder / f"vulkan-{district.code}-{job['id']}.txt"
    files = (reference, report, report.with_suffix(".csv"), devices)
    hashes = [fresh(p, ns) for p in files]
    info = course.verify(
        report,
        reference,
        pompidou=district.code == "pompidou",
        rivedroite=district.code == "rivedroite",
        marais=district.code == "marais",
        canal=district.code == "canal",
        vivienne=district.code == "vivienne",
        gares=district.code == "gares",
        boulevards=district.code == "boulevards",
        galeries=district.code == "galeries",
        chatelet=district.code == "chatelet",
        coeur=district.code == "coeur",
        cite=district.code == "cite",
        rives=district.code == "rives",
        monuments=district.code == "monuments",
        visite=tour,
        balanced=district.balanced,
    )
    meta = info["profile"]
    device = sdl.device(meta["Video driver"], meta["Renderer"], meta["Driver"], model)
    if (
        device != startup_device(devices.read_text(), model)
        or (startup is not None and device != startup)
        or not (
            meta.get("IKAROS") == sdl.VERSION
            or (startup is None and meta.get("IKAROS") in ("0.44.0", "0.43.0", "0.42.0", "0.41.0", "0.22.0-rc.1", "0.22.0-dev", "0.22.0-rc.1+paris", "0.23.0-dev", "0.30.0"))
        )
        or meta.get("Present") != ("offscreen" if district.texture else "immediate")
        or meta.get("Fullscreen") != ("no" if district.texture else "yes")
    ):
        raise ValueError("Profil, GPU ou affichage différent de la demande")
    display = "hors écran" if district.texture else "plein écran"
    checksums = [
        f"{digest}  {path.name}" for digest, path in zip(hashes, files, strict=True)
    ]
    if tour:
        return "\n".join(
            [
                stem,
                f"{device[1]} • {device[2]} • {device[0]} • Vulkan • 1920 × 1200 {display}",
                f"{district.label} • visite FPV Acro • sans chronométrage",
                f"{info['frames']} images conformes à la trajectoire CPU • {district.seconds} s simulées",
                *(
                    f"{name} • {frames} images"
                    for name, frames in info["zones"].items()
                ),
                *checksums,
                "",
            ]
        )
    stats = info["all"]
    quality = ("Équilibré • définition adaptative • sans limiteur • MSAA 4× • TAA"
               if district.balanced else "Extrême 110 % • scène et reflets 2112 × 1320 • sans limiteur • MSAA 4× • TAA"
               if district.code in ("canal", "galeries", "boulevards", "vivienne", "gares") else "Moyen dynamique • MSAA 4× • TAA • limite 60 FPS")
    return "\n".join(
        [
            stem,
            f"{device[1]} • {device[2]} • {device[0]} • Vulkan • 1920 × 1200 {display}",
            f"{district.label} • FPV Acro • {quality}",
            f"{stats['frames']} images conformes à la trajectoire CPU • {district.seconds} s simulées",
            f"{stats['fps']:.3f} FPS en moyenne • p99 {stats['p99']:.3f} ms • maximum {stats['maximum']:.3f} ms à {stats['worst_s']:.2f} s ({stats['worst_zone']})",
            f"Scène {stats['scene_min']} % minimum • reflets {stats['reflection_min']} % minimum • {stats['over20']} images au-dessus de 20 ms",
            *([f"{stats['under48']} images au-delà de 1 000 / 48 ms"] if district.balanced else []),
            *(
                f"{name} • {v['frames']} images • p99 {v['p99']:.3f} ms"
                + (f" • {v['fps']:.2f} FPS • {meta['Train frames ' + name]} images avec rames" if district.code == "gares" else "")
                + (f" • {v['under48']} images sous 48 i/s" if district.balanced else "")
                for name, v in info["zones"].items()
            ),
            *checksums,
            "",
        ]
    )


def verify(root, model, job):
    district = profile(job)
    path = root / "runs" / f"bilan-{district.code}-780m-{job['id']}.txt"
    if job["bilan"] != path.name or fresh(path, job["debut_ns"]) != job["sha256"]:
        raise ValueError("Bilan de vol absent ou modifié")
    text = path.read_text()
    if text != summary(root, model, job, text.partition("\n")[0]):
        raise ValueError("Données de vol modifiées")
    return text.rstrip()


def run(root, model, job, build):
    district = profile(job)
    cpu, gpu = build(district.code + "_test"), build("ikaros_gpu")
    reference = root / "runs" / f"reference-{district.code}-{job['id']}.csv"
    if reference.is_symlink() or reference.exists():
        raise ValueError("Référence déjà présente")
    subprocess.run([cpu, "--trace", reference], cwd=root, check=True)
    action = (
        "visite en plein écran"
        if district.tour
        else "mesure hors écran"
        if district.texture
        else "garder IKAROS au premier plan"
    )
    print(
        f"FPV • {district.label} • {action} pendant {district.seconds} secondes.",
        flush=True,
    )
    start = time.time_ns()
    try:
        log = subprocess.check_output(
            [gpu, *district.arguments],
            cwd=root,
            stderr=subprocess.STDOUT,
            text=True,
        )
    except subprocess.CalledProcessError as e:
        raise ValueError(f"{district.label} • {(e.output or '')[-300:]}") from e
    device = startup_device(log, model)
    names = re.findall(
        rf"^Rapport • runs/({district.code}-{district.presentation}-[0-9]+)\.txt$",
        log,
        re.MULTILINE,
    )
    if len(names) != 1 or int(names[0].rpartition("-")[2]) < start // 1_000_000:
        raise ValueError("Rapport de vol ancien ou ambigu")
    checks = root / "runs" / f"vulkan-{district.code}-{job['id']}.txt"
    with checks.open("x") as f:
        f.writelines(
            s + "\n" for s in log.splitlines() if s.startswith("Contrôle Vulkan • ")
        )
    text = summary(root, model, job, names[0], device)
    path = root / "runs" / f"bilan-{district.code}-780m-{job['id']}.txt"
    with path.open("x") as f:
        f.write(text)
    job.update(bilan=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
    print(verify(root, model, job))
