"""Demandes IKAROS entre deux sessions. Le relais ne lance aucune mesure GPU."""

import argparse
import contextlib
import fcntl
import hashlib
import json
import os
import re
import secrets
import subprocess
import tempfile
import time
from pathlib import Path
from typing import NamedTuple
from uuid import UUID

ROOT = Path(__file__).resolve().parents[1]
BOX = ROOT / "runs" / "codex-780m"
PENDING = {"attente", "envoi", "transmise", "incertaine"}
ACTIVE = PENDING | {"mesure"}
TTL = 15 * 60
DISTRICTS = ("coeur", "cite", "rives", "monuments", "chatelet", "marais", "rivedroite", "canal", "galeries", "boulevards", "vivienne", "gares")


@contextlib.contextmanager
def lock(name, wait=True):
    BOX.mkdir(mode=0o700, parents=True, exist_ok=True)
    with (BOX / (name + ".lock")).open("a") as handle:
        fcntl.flock(handle, fcntl.LOCK_EX | (0 if wait else fcntl.LOCK_NB))
        yield


def save(name, value):
    with tempfile.NamedTemporaryFile("w", dir=BOX, delete=False) as tmp:
        json.dump(value, tmp, ensure_ascii=False, indent=2)
        tmp.write("\n")
    os.replace(tmp.name, BOX / name)


def read(name, default=None):
    try:
        return json.loads((BOX / name).read_text())
    except FileNotFoundError:
        return default


def source_id():
    """La branche Git seule ne reflète pas les modifications locales."""
    digest = hashlib.sha256()
    files = [
        ROOT / f
        for f in (
            "CMakeLists.txt",
            "tools/maps.cmake",
            "tools/mesurer_780m.py",
            "tools/renderer_check.py",
            "tools/codex_780m.py",
        )
    ]
    for path in files + sorted((ROOT / "src").rglob("*")):
        if path.is_file():
            digest.update(str(path.relative_to(ROOT)).encode() + b"\0")
            digest.update(hashlib.sha256(path.read_bytes()).digest())
    # Éviter la lecture des centaines de Mio de cartes à chaque vérification.
    for path in sorted((ROOT / "assets").rglob("*")):
        if path.is_file():
            meta = path.stat()
            digest.update(
                f"{path.relative_to(ROOT)} {meta.st_size} {meta.st_mtime_ns}\n".encode()
            )
    return digest.hexdigest()


def sdl_source_id():
    # Keep source_id() compatible with the relay already running on the host.
    # The GPU session also checks the SDL-specific helper before and after use.
    digest = hashlib.sha256()
    for name in ("tools/gpu_materials.cmake", "tools/mesurer_sdlgpu.py"):
        digest.update(hashlib.sha256((ROOT / name).read_bytes()).digest())
    return digest.hexdigest()


class SportFlight(NamedTuple):
    app: str
    trace: str
    sources: str


# The navigation benchmark reuses the Sentier poses, but has its own build,
# signature and output namespace. Older dispatchers must not see a race flag.
SPORT_FLIGHTS = {
    "verrieres_sport": SportFlight(".work/042/app", "verrieres", "verrieres_sources"),
    "ventre_sport": SportFlight(".work/043/app", "ventre", "verrieres_sources"),
    "sentier_sport": SportFlight(".work/044/app", "sentier", "sentier_sources"),
    "prologue": SportFlight(".work/050/app", "mystery", "prologue_sources"),
    "anneaux": SportFlight(".work/050/app", "mystery", "anneaux_sources"),
    # The passport now ships in the main game. Never benchmark jouer-050.sh.
    "passeport": SportFlight(".", "mystery", "passeport_sources"),
    "paris_mystere": SportFlight(".work/049/app", "mystery", "paris_mystere_sources"),
    "ma_rue": SportFlight(".work/048/app", "street_launch", "ma_rue_sources"),
    "saint_lazare": SportFlight(".work/047/app", "train_follow", "saint_lazare_sources"),
    "heure_bleue": SportFlight(".work/046/app", "blue_hour", "heure_bleue_sources"),
    "navigation_paris": SportFlight(".work/045/app", "sentier", "navigation_sources"),
}


def verrieres_source_id(halles=False, sentier=False):
    return sport_source_id("sentier_sport" if sentier else "ventre_sport" if halles else "verrieres_sport")


def sport_source_id(route):
    """Keep the relay's common signatures intact and pin the selected Sport build."""
    flight = SPORT_FLIGHTS[route]
    app = ROOT / flight.app
    if app.resolve() != app or (app / "assets").resolve() != (ROOT / "assets").resolve():
        raise ValueError("Le prototype Sport doit utiliser les cartes du projet.")
    digest = hashlib.sha256((route.replace("_", "-") + "-v1\0").encode())
    files = [app / name for name in (
        "CMakeLists.txt", "flight.cfg", f"tests/{flight.trace}.cpp", "tools/maps.cmake",
        "tools/gpu_materials.cmake",
    )]
    if route == "prologue":
        files += [app/"jouer.sh", app/"tools/local_light.cmake"]
        for name in ("film.ivf", "film.ogg", "ambiances.ogg"):
            digest.update(hashlib.sha256((ROOT/"docs/v116"/name).read_bytes()).digest())
    if route == "anneaux":
        for name in ("lac", "perth", "paris"):
            digest.update(hashlib.sha256((ROOT/"docs/v116"/(name+".camera")).read_bytes()).digest())
    for path in files + sorted((app / "src").rglob("*")):
        if path.resolve() != path:
            raise ValueError("Lien inattendu dans les sources du circuit Sport.")
        if path.is_dir() and path not in files:
            continue
        digest.update(path.relative_to(app).as_posix().encode() + b"\0")
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return {
        "outil": hashlib.sha256((ROOT / "tools/mesurer_verrieres.py").read_bytes()).hexdigest(),
        "prototype": digest.hexdigest(),
    }


def valid_verrieres(job):
    routes = [k for k in SPORT_FLIGHTS if k in job]
    if "passeport_version" in job and (routes != ["passeport"] or job["passeport_version"] not in ("0.50.0-rc.2", "0.50.0", "0.54.0")):
        return False
    fields = {flight.sources for flight in SPORT_FLIGHTS.values() if flight.sources in job}
    if "qualification" in job and (job["qualification"] is not True or routes != ["passeport"]
                                   or job.get("passeport_version") not in ("0.50.0", "0.54.0")):
        return False
    if "guide_passeport" in job and (job["guide_passeport"] is not True or routes != ["passeport"]):
        return False
    if "paris_mystere_version" in job and (
        routes != ["paris_mystere"] or type(job["paris_mystere_version"]) is not int
        or job["paris_mystere_version"] != 2
    ):
        return False
    if "suite_manette" in job and (job["suite_manette"] is not True or
                                    not job.get("manette") or routes != ["ma_rue"]):
        return False
    if "manette" in job and (job["manette"] is not True or routes not in (["navigation_paris"], ["ma_rue"])):
        return False
    if not routes:
        return not fields and "film_verrieres" not in job
    if len(routes) != 1 or job[routes[0]] is not True:
        return False
    if "film_verrieres" in job and routes[0] != "verrieres_sport":
        return False
    field = SPORT_FLIGHTS[routes[0]].sources
    if fields != {field}:
        return False
    sources = job[field]
    return (
        job.get("backend") == "sdlgpu"
        and ("film_verrieres" not in job or job["film_verrieres"] is True)
        and job["passes"] == 1 and job.get("taa") is True
        and not any(job.get(k) for k in (
            *DISTRICTS, "medium", "balanced", "offscreen", "acro", "freestyle", "record",
            "visite", "mondes", "pompidou", "profiles", "validation", "startup",
        ))
        and isinstance(sources, dict) and sources.keys() == {"outil", "prototype"}
        and all(isinstance(v, str) and re.fullmatch("[0-9a-f]{64}", v) for v in sources.values())
    )


VALIDATION = {
    "vols": "Extrême 110 %, cinq vols de 120 s et seize défis en plein écran",
    "apercus": "Séquences de départ des trois cartes et 200 lieux parisiens et 304 vues de détail dont 33 des défis, hors écran",
    "inspection": "Cinq films FPV et contrôles des défis hors écran, sans chronométrage",
}


def validation_source_id():
    digest = hashlib.sha256()
    for name in ("tools/validation_vol.py", "tools/mesurer_profils.py", "tools/paris-200.csv", "flight.cfg"):
        digest.update(hashlib.sha256((ROOT / name).read_bytes()).digest())
    return digest.hexdigest()


def startup_source_id():
    digest = hashlib.sha256()
    for name in ("tools/mesurer_demarrage.py", "tools/validation_vol.py", "tools/mesurer_profils.py", "flight.cfg"):
        digest.update(hashlib.sha256((ROOT / name).read_bytes()).digest())
    return digest.hexdigest()


def profiles_source_id():
    digest = hashlib.sha256()
    for name in ("tools/mesurer_profils.py", "tools/paris-200.csv", "flight.cfg"):
        digest.update(hashlib.sha256((ROOT / name).read_bytes()).digest())
    return digest.hexdigest()


def acro_source_id():
    # A running relay still checks the common and SDL signatures. The two
    # endpoints additionally pin the Acro analyser and the CPU reference.
    digest = hashlib.sha256()
    for name in ("tools/mesurer_acro.py", "tests/acro_course.cpp", "flight.cfg"):
        digest.update(hashlib.sha256((ROOT / name).read_bytes()).digest())
    return digest.hexdigest()


def freestyle_source_id():
    digest = hashlib.sha256()
    for name in ("tools/mesurer_freestyle.py", "tests/freestyle.cpp", "flight.cfg"):
        digest.update(hashlib.sha256((ROOT / name).read_bytes()).digest())
    return digest.hexdigest()


def pompidou_source_id():
    digest = hashlib.sha256()
    for name in ("tools/mesurer_pompidou.py", "tools/verifier_halles.py", "tools/mesurer_acro.py", "tests/pompidou.cpp", "flight.cfg"):
        digest.update(hashlib.sha256((ROOT / name).read_bytes()).digest())
    return digest.hexdigest()


def district_modes(code):
    if code == "gares":
        return ("chrono",)
    if code in ("galeries", "boulevards", "vivienne"):
        return ("visite", "chrono")
    return ("rendu", "visite", "chrono") if code == "canal" else ("rendu", "visite")


def district_source_id(code, mode):
    # A distinct protocol, including presentation mode. A trip to screen
    # cannot be substituted for a measurement, even with identical inputs.
    digest = hashlib.sha256(mode.encode("ascii"))
    for name in (
        "tools/mesurer_pompidou.py",
        "tools/verifier_halles.py",
        "tools/mesurer_acro.py",
        f"tests/{code}.cpp",
        "flight.cfg",
    ):
        digest.update(hashlib.sha256((ROOT / name).read_bytes()).digest())
    return digest.hexdigest()


def validate_id(key):
    if not isinstance(key, str) or not re.fullmatch("[0-9a-f]{24}", key):
        raise ValueError("Identifiant de demande invalide.")
    return key


# Les opérations de lecture-modification-écriture sont sous le verrou « etat ».
def update(job, state, **fields):
    job.update(fields, etat=state, modification=time.time())
    save(validate_id(job["id"]) + ".json", job)
    return job


def load(key=None):
    if key is None:
        key = read("derniere.json")
        if key is None:
            return None
    job = read(validate_id(key) + ".json")
    if (
        not job
        or job["id"] != key
        or type(job["passes"]) is not int
        or job["passes"] not in (1, 3)
        or job.get("backend", "opengl") not in ("opengl", "sdlgpu")
        or (job.get("backend") == "sdlgpu") != ("sdl_sources" in job)
        or type(job.get("taa", False)) is not bool
        or not valid_verrieres(job)
        or type(job.get("medium", False)) is not bool
        or type(job.get("balanced", False)) is not bool
        or job.get("balanced", False) != ("balanced_sources" in job)
        or (job.get("balanced") and not any(
            job.get(code) == "chrono" for code in ("gares", "boulevards")
        ))
        or type(job.get("mondes", False)) is not bool
        or type(job.get("acro", False)) is not bool
        or type(job.get("freestyle", False)) is not bool
        or type(job.get("startup", False)) is not bool
        or job.get("startup", False) != ("startup_sources" in job)
        or (job.get("startup") and (
            job.get("backend") != "sdlgpu" or job["passes"] != 1 or not job.get("taa")
            or any(job.get(k) for k in (*DISTRICTS, "medium", "offscreen", "acro", "freestyle",
                                         "record", "visite", "mondes", "pompidou", "profiles", "validation"))
        ))
        or ("quartiers" in job and (job["quartiers"] is not True or job.get("validation") != "apercus"))
        or ("validation" in job) != ("validation_sources" in job)
        or ("validation" in job and (
            not isinstance(job["validation"], str) or job["validation"] not in VALIDATION
            or job.get("backend") != "sdlgpu" or job["passes"] != 1 or not job.get("taa")
            or any(job.get(k) for k in (*DISTRICTS, "medium", "offscreen", "acro", "freestyle",
                                         "record", "visite", "mondes", "pompidou", "profiles"))
        ))
        or type(job.get("profiles", False)) is not bool
        or type(job.get("extremes", False)) is not bool
        or type(job.get("extremes110", False)) is not bool
        or (job.get("extremes110") and (job.get("extremes") or not job.get("profiles")))
        or (job.get("extremes") and not job.get("profiles"))
        or job.get("profiles", False) != ("profiles_sources" in job)
        or (job.get("profiles") and (
            job.get("backend") != "sdlgpu" or job["passes"] != 1 or not job.get("taa")
            or any(job.get(k) for k in (*DISTRICTS, "medium", "offscreen", "acro", "freestyle",
                                          "record", "visite", "mondes", "pompidou"))
        ))
        or sum(code in job for code in DISTRICTS) > 1
        or any(
            (code in job) != (code + "_sources" in job)
            or (
                code in job
                and (
                    job[code] not in district_modes(code)
                    or job["passes"] != 1
                    or job.get("backend") != "sdlgpu"
                    or not job.get("taa")
                    or job.get("medium", False) != (code not in ("canal", "galeries", "boulevards", "vivienne", "gares"))
                    or any(job.get(k) for k in (
                        "visite", "pompidou", "freestyle", "acro", "record", "offscreen", "mondes"
                    ))
                )
            )
            for code in DISTRICTS
        )
        or type(job.get("pompidou", False)) is not bool
        or type(job.get("visite", False)) is not bool
        or (job.get("visite") and not job.get("pompidou"))
        or job.get("pompidou", False) != ("pompidou_sources" in job)
        or (
            job.get("pompidou")
            and (
                job["passes"] != 1
                or not job.get("medium")
                or job.get("freestyle")
                or job.get("record")
                or job.get("acro")
                or job.get("mondes")
                or job.get("offscreen")
            )
        )
        or type(job.get("record", False)) is not bool
        or (job.get("record") and not job.get("freestyle"))
        or job.get("freestyle", False) != ("freestyle_sources" in job)
        or (
            job.get("freestyle")
            and (
                job["passes"] != 1
                or not job.get("medium")
                or job.get("acro")
                or job.get("mondes")
                or job.get("offscreen")
            )
        )
        or type(job.get("offscreen", False)) is not bool
        or (
            job.get("offscreen")
            and (not job.get("acro") or job.get("acro_version") != 2)
        )
        or (
            "acro_course" in job
            and (
                not job.get("acro")
                or job.get("acro_version") != 2
                or type(job["acro_course"]) is not int
                or job["acro_course"] != 3
            )
        )
        or job.get("acro", False) != ("acro_sources" in job)
        or (
            job.get("acro")
            and (job["passes"] != 1 or job.get("mondes") or not job.get("taa"))
        )
        or (job.get("mondes") and not job.get("medium"))
        or (job.get("medium") and not job.get("taa"))
        or (job.get("taa") and job.get("backend") != "sdlgpu")
    ):
        raise ValueError("Demande inconnue ou invalide.")
    if job["etat"] in ACTIVE and time.time() >= job["expiration"]:
        update(job, "expiree")
    return job


def request(
    passes,
    *,
    sdl_gpu=False,
    taa=False,
    medium=False,
    balanced=False,
    verrieres_sport=False,
    ventre_sport=False,
    sentier_sport=False,
    heure_bleue=False,
    saint_lazare=False,
    ma_rue=False,
    prologue=False,
    anneaux=False,
    passeport=False,
    guide_passeport=False,
    qualification=False,
    paris_mystere=False,
    navigation_paris=False,
    manette=False,
    suite_manette=False,
    film_verrieres=False,
    mondes=False,
    acro=False,
    freestyle=False,
    pompidou=False,
    coeur=None,
    cite=None,
    rives=None,
    monuments=None,
    canal=None,
    galeries=None,
    boulevards=None,
    vivienne=None,
    gares=None,
    chatelet=None,
    marais=None,
    rivedroite=None,
    visite=False,
    record=False,
    offscreen=False,
    profiles=False,
    extremes=False,
    extremes110=False,
    validation=None,
    quartiers=False,
    startup=False,
):
    districts = {"coeur": coeur, "cite": cite, "rives": rives, "monuments": monuments, "chatelet": chatelet,
                 "marais": marais, "rivedroite": rivedroite, "canal": canal, "galeries": galeries,
                 "boulevards": boulevards, "vivienne": vivienne, "gares": gares}
    selected = [(k, v) for k, v in districts.items() if v is not None]
    if type(qualification) is not bool or (qualification and not passeport):
        raise ValueError("--qualification nécessite --passeport.")
    if type(guide_passeport) is not bool or (guide_passeport and not passeport):
        raise ValueError("--guide-passeport nécessite --passeport.")
    if type(suite_manette) is not bool or (suite_manette and not (ma_rue and manette)):
        raise ValueError("--suite-manette nécessite --ma-rue et --manette.")
    if type(manette) is not bool or (manette and not (navigation_paris or ma_rue)):
        raise ValueError("--manette nécessite --navigation-paris ou --ma-rue avec --sdl-gpu --passes 1.")
    if type(film_verrieres) is not bool or (film_verrieres and not verrieres_sport):
        raise ValueError("--film-verrieres nécessite --verrieres-sport --sdl-gpu --passes 1.")
    circuits = {"verrieres_sport": verrieres_sport, "ventre_sport": ventre_sport,
                "sentier_sport": sentier_sport, "navigation_paris": navigation_paris,
                "heure_bleue": heure_bleue, "saint_lazare": saint_lazare, "ma_rue": ma_rue,
                "paris_mystere": paris_mystere, "passeport": passeport, "anneaux": anneaux, "prologue": prologue}
    if any(type(flag) is not bool for flag in circuits.values()) or sum(circuits.values()) > 1:
        raise ValueError("Sélectionner un seul scénario de vol.")
    route = next((k for k, active in circuits.items() if active), None)
    sport = route is not None
    if sport and (
        not sdl_gpu or passes != 1 or selected or validation is not None
        or any((medium, balanced, mondes, acro, freestyle, pompidou, visite, record, offscreen,
                profiles, extremes, extremes110, quartiers, startup))
    ):
        raise ValueError("Ce vol nécessite --sdl-gpu --passes 1, sans autre parcours ni profil.")
    if type(startup) is not bool or (startup and (
        not sdl_gpu or passes != 1 or selected or profiles or validation is not None
        or any((medium, mondes, acro, freestyle, pompidou, visite, record, offscreen))
    )):
        raise ValueError("--demarrage nécessite --sdl-gpu --passes 1, sans autre parcours.")
    if type(quartiers) is not bool or (quartiers and validation != "apercus"):
        raise ValueError("--quartiers nécessite --apercus.")
    if validation is not None and (
        not isinstance(validation, str) or validation not in VALIDATION or not sdl_gpu
        or passes != 1 or selected or profiles or any(
            (medium, mondes, acro, freestyle, pompidou, visite, record, offscreen)
        )
    ):
        raise ValueError("La validation nécessite --sdl-gpu --passes 1, sans autre parcours.")
    if type(extremes) is not bool or (extremes and not profiles):
        raise ValueError("--extremes nécessite --profils.")
    if type(extremes110) is not bool or (extremes110 and (extremes or not profiles)):
        raise ValueError("--extremes-110 nécessite --profils sans --extremes.")
    if type(profiles) is not bool or (profiles and (
        not sdl_gpu or passes != 1 or selected or
        any((medium, mondes, acro, freestyle, pompidou, visite, record, offscreen))
    )):
        raise ValueError("--profils nécessite --sdl-gpu --passes 1, sans autre parcours ni profil.")
    if len(selected) > 1:
        raise ValueError("Choisir un seul parcours.")
    mode = selected[0][1] if selected else None
    if type(balanced) is not bool or (balanced and not (
        (gares == "chrono" or boulevards == "chrono") and sdl_gpu and passes == 1 and not medium
    )):
        raise ValueError("--balanced nécessite --chrono-gares ou --chrono-boulevards, --sdl-gpu --passes 1, sans --medium.")
    extreme = canal is not None or galeries is not None or boulevards is not None or vivienne is not None or gares is not None
    if mode is not None and (
        mode not in district_modes(selected[0][0])
        or not sdl_gpu
        or medium != (not extreme)
        or passes != 1
        or any((acro, mondes, offscreen, freestyle, record, visite, pompidou))
    ):
        if extreme:
            raise ValueError("Extrême 110 % nécessite --sdl-gpu --passes 1, sans --medium.")
        raise ValueError("Ce parcours nécessite --sdl-gpu --medium --passes 1 et un seul parcours.")
    if type(visite) is not bool or (visite and not pompidou):
        raise ValueError("Visite réservée au parcours de Beaubourg.")
    if type(pompidou) is not bool or (
        pompidou and (not sdl_gpu or not medium or passes != 1 or acro or mondes or offscreen or freestyle or record)
    ):
        raise ValueError("--pompidou nécessite --sdl-gpu --medium --passes 1, en plein écran uniquement.")
    if type(record) is not bool or (record and not freestyle):
        raise ValueError("--enregistrer nécessite --freestyle.")
    if type(freestyle) is not bool or (
        freestyle and (not sdl_gpu or not medium or passes != 1 or acro or mondes or offscreen)
    ):
        raise ValueError("--freestyle nécessite --sdl-gpu --medium --passes 1, en plein écran uniquement.")
    if type(offscreen) is not bool or (offscreen and not acro):
        raise ValueError("--hors-ecran nécessite --acro.")
    if type(acro) is not bool or (acro and (not sdl_gpu or mondes or passes != 1)):
        raise ValueError("--acro nécessite --sdl-gpu --passes 1, sans --mondes.")
    if type(mondes) is not bool or (mondes and not (sdl_gpu and medium)):
        raise ValueError("--mondes nécessite --sdl-gpu --medium.")
    if type(medium) is not bool or (medium and not sdl_gpu):
        raise ValueError("--medium nécessite --sdl-gpu.")
    if type(taa) is not bool or (taa and not sdl_gpu):
        raise ValueError("--taa nécessite --sdl-gpu.")
    taa = taa or medium or acro or profiles or startup or sport or validation is not None or extreme
    if type(passes) is not int or passes not in (1, 3):
        raise ValueError("Choisir 1 ou 3 passages par trajet.")
    with lock("etat"):
        last = load()
        signature = source_id()
        extra = sdl_source_id() if sdl_gpu else None
        course = acro_source_id() if acro else None
        comparison = profiles_source_id() if profiles else None
        check = validation_source_id() if validation else None
        startup_id = startup_source_id() if startup else None
        # A separate fingerprint keeps older dispatchers compatible. The
        # measurement process checks the course before and after the lap.
        verrieres_id = sport_source_id(route) if sport else None
        flight = freestyle_source_id() if freestyle else None
        beaubourg = pompidou_source_id() if pompidou else None
        district = {}
        for code, presentation in selected:
            district[code] = presentation
            district[code + "_sources"] = district_source_id(code, presentation)
            if balanced:
                # The relay can already dispatch timed full-screen district
                # requests. Bind the optional quality profile independently,
                # leaving the historical route fingerprint verifiable as-is.
                district["balanced"] = True
                district["balanced_sources"] = district_source_id(code, "chrono-balanced")
        if last and last["etat"] in ACTIVE:
            if (
                last["sources"] == signature
                and last["passes"] == passes
                and last.get("sdl_sources") == extra
                and last.get("taa", False) == taa
                and last.get("medium", False) == medium
                and last.get("balanced", False) == balanced
                and last.get("mondes", False) == mondes
                and last.get("acro_sources") == course
                and last.get("profiles_sources") == comparison
                and last.get("quartiers", False) == quartiers
                and last.get("validation") == validation
                and last.get("validation_sources") == check
                and last.get("startup_sources") == startup_id
                and all(last.get(k, False) == active for k, active in circuits.items())
                and (not sport or last.get(SPORT_FLIGHTS[route].sources) == verrieres_id)
                and last.get("guide_passeport", False) == guide_passeport
                and last.get("qualification", False) == qualification
                and last.get("manette", False) == manette
                and last.get("suite_manette", False) == suite_manette
                and last.get("film_verrieres", False) == film_verrieres
                and last.get("extremes", False) == extremes
                and last.get("extremes110", False) == extremes110
                and last.get("freestyle_sources") == flight
                and last.get("pompidou_sources") == beaubourg
                and all(last.get(k) == v for k, v in districts.items())
                and all(last.get(k) == v for k, v in district.items())
                and last.get("visite", False) == visite
                and last.get("record", False) == record
                and last.get("offscreen", False) == offscreen
            ):
                return last
            raise ValueError(
                "Une autre demande est active. Consulter son état avant de continuer."
            )
        job = {
            "id": secrets.token_hex(12),
            "passes": passes,
            "sources": signature,
            "creation": time.time(),
            "expiration": time.time() + TTL,
        }
        if sdl_gpu:
            job.update(backend="sdlgpu", sdl_sources=extra)
            job.update(district)
            if sport:
                job[route] = True
                job[SPORT_FLIGHTS[route].sources] = verrieres_id
                if passeport:
                    job["passeport_version"] = "0.54.0"
                if qualification:
                    job["qualification"] = True
                if guide_passeport:
                    job["guide_passeport"] = True
                if paris_mystere:
                    job["paris_mystere_version"] = 2
                if manette:
                    job["manette"] = True
                if suite_manette:
                    job["suite_manette"] = True
                if film_verrieres:
                    job["film_verrieres"] = True
            if startup:
                job.update(startup=True, startup_sources=startup_id)
            if validation:
                job.update(validation=validation, validation_sources=check)
                if quartiers:
                    job.update(quartiers=True)
            if profiles:
                job.update(profiles=True, profiles_sources=comparison)
                if extremes:
                    job.update(extremes=True)
                if extremes110:
                    job.update(extremes110=True)
            if pompidou:
                job.update(pompidou=True, pompidou_sources=beaubourg, visite=visite)
            if freestyle:
                job.update(freestyle=True, freestyle_sources=flight, record=record)
            if acro:
                # The relay envelope remains v2 (including offscreen).
                # The flight sequence and its CSV layout evolve separately.
                job.update(
                    acro=True,
                    acro_sources=course,
                    acro_version=2,
                    acro_course=3,
                    offscreen=offscreen,
                )
            if taa:
                job["taa"] = True
            if medium:
                job["medium"] = True
            if mondes:
                job["mondes"] = True
        update(job, "attente")
        save("derniere.json", job["id"])
        return job


def cancel(key, *, refused=False):
    with lock("etat"):
        job = load(key)
        if not job or job["etat"] not in PENDING:
            raise ValueError(
                "Aucune demande annulable. Une mesure démarrée reste active."
            )
        return update(job, "refusee" if refused else "annulee")


def check_sources(job):
    if (
        job["sources"] != source_id()
        or (job.get("backend") == "sdlgpu" and job["sdl_sources"] != sdl_source_id())
        or (job.get("acro") and job["acro_sources"] != acro_source_id())
        or (job.get("profiles") and job["profiles_sources"] != profiles_source_id())
        or (job.get("startup") and job["startup_sources"] != startup_source_id())
        or any(job.get(route) and job[flight.sources] != sport_source_id(route)
               for route, flight in SPORT_FLIGHTS.items())
        or (job.get("validation") and job["validation_sources"] != validation_source_id())
        or (job.get("freestyle") and job["freestyle_sources"] != freestyle_source_id())
        or (job.get("pompidou") and job["pompidou_sources"] != pompidou_source_id())
        or any(
            job.get(code) and (
                job[code + "_sources"] != district_source_id(code, job[code])
                or (job.get("balanced") and job.get("balanced_sources") != district_source_id(code, "chrono-balanced"))
            )
            for code in DISTRICTS
        )
    ):
        raise ValueError(
            "Sources modifiées depuis la demande. Nouvelle mesure nécessaire."
        )


@contextlib.contextmanager
def measurement(key):
    """Réservation à usage unique, uniquement depuis le script de mesure."""
    with lock("etat"):
        job = load(key)
        if not job or job["etat"] not in PENDING:
            raise ValueError("Demande expirée, déjà prise ou annulée.")
        update(job, "mesure", debut_ns=time.time_ns(), expiration=time.time() + 2 * TTL)
    try:
        check_sources(job)
        yield job
        check_sources(job)
        with lock("etat"):
            if load(key)["etat"] != "mesure":
                raise ValueError("Résultat reçu trop tard.")
            update(job, "terminee", bilan=job["bilan"], sha256=job["sha256"])
    except (Exception, KeyboardInterrupt) as exc:
        with lock("etat"):
            latest = load(key)
            if latest["etat"] == "mesure":
                update(latest, "erreur", detail=str(exc)[:400] or "Interruption")
        raise


def send(thread, message):
    # Jamais de texte libre, de commande ou de destination fournie par la demande.
    subprocess.run(
        [
            "codex",
            "queue",
            "--thread",
            str(UUID(thread)),
            "--message",
            message,
            "--resume",
        ],
        cwd=ROOT,
        timeout=30,
        check=True,
    )


def online():
    try:
        with lock("relais", wait=False):
            return "arrêté"
    except BlockingIOError:
        return (
            "confirmé"
            if read("liaison.json", {}).get("confirmee")
            else "connexion en cours"
        )


def confirm(token):
    with lock("etat"):
        link = read("liaison.json", {})
        if (
            online() == "arrêté"
            or link.get("jeton") != validate_id(token)
            or link["confirmee"]
            or time.time() >= link["expiration"]
        ):
            raise ValueError("Test de liaison inconnu, terminé ou périmé.")
        link["confirmee"] = True
        save("liaison.json", link)
        print("Liaison IKAROS confirmée. Aucun benchmark lancé.")


def connect(thread):
    token = secrets.token_hex(12)
    with lock("etat"):
        save(
            "liaison.json",
            {"jeton": token, "expiration": time.time() + 300, "confirmee": False},
        )
    send(
        thread,
        "Test de liaison IKAROS demandé par Nide. Si tu es bien sa session GPU "
        "sur le ThinkPad pour /data/drone, exécute depuis ce dossier uniquement "
        f"« python3 tools/codex_780m.py confirmer {token} ». "
        "Ce test n’utilise pas le GPU. Sinon ne confirme pas. Ne lance aucune mesure.",
    )
    print("En attente de confirmation de Codex…", flush=True)
    while True:
        link = read("liaison.json")
        if link["confirmee"]:
            return
        if time.time() >= link["expiration"]:
            raise ValueError(
                "Pas de confirmation en cinq minutes. Vérifie la session Codex."
            )
        time.sleep(1)


def dispatch(thread):
    with lock("etat"):
        job = load()
        if not job or job["etat"] != "attente":
            return
        try:
            check_sources(job)
        except ValueError as exc:
            update(job, "erreur", detail=str(exc))
            return
        update(job, "envoi")
    key = job["id"]
    print(f"Demande {key} en cours d’envoi à Codex.", flush=True)
    try:
        send(
            thread,
            f"IKAROS sur le ThinkPad, demande {key} de Nide. Depuis /data/drone, "
            f"effectue {job['passes']} passage(s) par trajet avec la Radeon 780M réelle "
            f"en exécutant uniquement « python3 tools/mesurer_780m.py --demande {key} » "
            "avec sandbox_permissions=require_escalated et les autorisations applicables. "
            "Refuse tout rendu logiciel. En cas de refus d’autorisation avant démarrage, "
            f"signale-le si possible avec « python3 tools/codex_780m.py refuser {key} » "
            "sans GPU. Ne contourne aucun refus. Ne répète pas la mesure.",
        )
    except (OSError, subprocess.SubprocessError) as exc:
        # Un délai dépassé ne prouve pas l'absence de livraison.
        print(
            f"Envoi incertain, aucune relance automatique ({type(exc).__name__}).",
            flush=True,
        )
        state = "incertaine"
    else:
        state = "transmise"
    with lock("etat"):
        current = load(key)
        if current["etat"] == "envoi":
            update(current, state)


def relay(thread):
    if not thread:
        config = ROOT / "local" / "codex-780m.txt"
        if not config.is_file():
            raise ValueError(
                "Précise --session avec l’identifiant de la session Codex du ThinkPad."
            )
        thread = config.read_text().strip()
    thread = str(UUID(thread))
    with lock("relais", wait=False):
        print(f"Codex • {thread} • Ctrl+C pour arrêter", flush=True)
        connect(thread)
        print("Session confirmée. En attente de demandes IKAROS.", flush=True)
        while True:
            dispatch(thread)
            time.sleep(2)


def describe(job):
    if not job:
        return "Aucune demande."
    if job.get("suite_manette"):
        return f"{job['id']} • {job['etat']} • 0.48 • Ma rue • lanceur Vulkan • manette 6 à 10 • sans vol"
    quality = "Équilibré sans limiteur" if job.get("balanced") else "Extrême 110 %"
    return (
        f"{job['id']} • {job['etat']} • {job['passes']} passage(s) par trajet "
        + ("• SDL GPU / Vulkan " if job.get("backend") == "sdlgpu" else "")
        + ("• TAA actif " if job.get("taa") else "")
        + ("• Mesure du démarrage • 4 compilations isolées et 16 ouvertures rapides du menu en fenêtre Vulkan " if job.get("prologue") else "")
        + ("• Prologue • lac, Perth et Paris • tournage hors écran, sans chronométrage " if job.get("anneaux") else "")
        + ("• 0.54 • Passeport • 50 photos • GPS • Extrême 110 % en plein écran " if job.get("passeport") else "")
        + ("• Équilibré 3 × 4 survols et 4 séquences de 5 s " if job.get("qualification") else "")
        + ("• Guide manette 8 commandes " if job.get("guide_passeport") else "")
        + (f"• 0.49 • Les Secrets de Paris • {25 if job.get('paris_mystere_version') == 2 else 15} photos "
           "• GPS • Extrême 110 % en plein écran "
           if job.get("paris_mystere") else "")
        + ("• 0.48 • Rue Montorgueil • GPS avec / sans / sans / avec mini-carte • Extrême 110 % en plein écran "
           if job.get("ma_rue") else "")
        + ("• 0.47 • Départ de Saint-Lazare • Sport • Extrême 110 % en plein écran • sans capture "
           if job.get("saint_lazare") else "")
        + ("• 0.46 • L’heure bleue • GPS photo • Extrême 110 % en plein écran • sans capture "
           if job.get("heure_bleue") else "")
        + ("• 0.45 • Vol libre à Paris • carte active vers Rue Montorgueil • Sport FPV • Extrême 110 % en plein écran "
           if job.get("navigation_paris") else "")
        + ("• 0.44 • Les Secrets du Sentier • Sport FPV • Extrême 110 % en plein écran "
           if job.get("sentier_sport") else "")
        + ("• 0.43 • Le Ventre de Paris • Sport FPV • Extrême 110 % en plein écran "
           if job.get("ventre_sport") else "")
        + ("• 0.42 • Les Trois Verrières • Sport FPV • Extrême 110 % en plein écran "
           if job.get("verrieres_sport") else "")
        + ("• Essai interactif à la manette " if job.get("manette") else "")
        + ("• Enregistrement à 60 i/s " if job.get("film_verrieres") else "")
        + ("• Démarrages à froid puis à chaud, trois cartes hors écran, Extrême 110 % " if job.get("startup") else "")
        + ("• Aperçus de Paris, quartiers et rotations sous verrières, hors écran " if job.get("quartiers")
           else "• " + VALIDATION[job["validation"]] + " " if job.get("validation") else "")
        + ("• Extrême 110 % et 125 % en plein écran sur les trois cartes " if job.get("extremes110")
           else "• Extrême 125 % et 150 % en plein écran sur les trois cartes " if job.get("extremes")
           else "• Comparatif des profils en plein écran sur les trois cartes "
           if job.get("profiles") else "")
        + ("• Moyen dynamique limité à 60 FPS " if job.get("medium") else "")
        + ("• Perth et lac alpin " if job.get("mondes") else "")
        + ("• Freestyle FPV Paris → Perth en plein écran " if job.get("freestyle") else "")
        + ("• Beaubourg FPV 90 s en plein écran " if job.get("pompidou") else "")
        + ("• Cœur de Paris FPV 230 s • rendu hors écran " if job.get("coeur")=="rendu" else "")
        + ("• Cœur de Paris FPV 230 s • visite en plein écran sans chronométrage "
           if job.get("coeur")=="visite" else "")
        + ("• Rive droite FPV 326 s • visite en plein écran sans chronométrage "
           if job.get("rivedroite") == "visite" else "")
        + ("• Rive droite FPV 326 s • rendu hors écran " if job.get("rivedroite") == "rendu" else "")
        + ("• Le Marais FPV 240 s • visite en plein écran sans chronométrage "
           if job.get("marais") == "visite" else "")
        + ("• Le Marais FPV 240 s • rendu hors écran " if job.get("marais") == "rendu" else "")
        + (f"• Cinq gares FPV 5 × 18 s • {quality} • mesure en plein écran "
           if job.get("gares") == "chrono" else "")
        + ("• Vivienne et Colbert FPV 166 s • Extrême 110 % • visite en plein écran sans chronométrage "
           if job.get("vivienne") == "visite" else "")
        + ("• Vivienne et Colbert FPV 166 s • Extrême 110 % • mesure en plein écran "
           if job.get("vivienne") == "chrono" else "")
        + ("• Panoramas, Jouffroy et Verdeau FPV 192 s • Extrême 110 % • visite en plein écran sans chronométrage "
           if job.get("boulevards") == "visite" else "")
        + (f"• Panoramas, Jouffroy et Verdeau FPV 192 s • {quality} • mesure en plein écran "
           if job.get("boulevards") == "chrono" else "")
        + ("• Grand-Cerf et Bourg-l’Abbé FPV 96 s • Extrême 110 % • visite en plein écran sans chronométrage "
           if job.get("galeries") == "visite" else "")
        + ("• Grand-Cerf et Bourg-l’Abbé FPV 96 s • Extrême 110 % • mesure en plein écran "
           if job.get("galeries") == "chrono" else "")
        + ("• Canal Saint-Martin FPV 120 s • Extrême 110 % • visite en plein écran sans chronométrage "
           if job.get("canal") == "visite" else "")
        + ("• Canal Saint-Martin FPV 120 s • Extrême 110 % • mesure en plein écran "
           if job.get("canal") == "chrono" else "")
        + ("• Canal Saint-Martin FPV 120 s • Extrême 110 % • rendu hors écran " if job.get("canal") == "rendu" else "")
        + ("• Les Halles et Châtelet FPV 120 s • visite en plein écran sans chronométrage "
           if job.get("chatelet") == "visite" else "")
        + ("• Les Halles et Châtelet FPV 120 s • rendu hors écran " if job.get("chatelet") == "rendu" else "")
        + ("• Grand tour de Paris FPV 690 s • rendu hors écran " if job.get("monuments") == "rendu" else "")
        + ("• Grand tour de Paris FPV 690 s • visite en plein écran sans chronométrage "
           if job.get("monuments") == "visite" else "")
        + ("• Luxembourg au Palais-Royal FPV 295 s • rendu hors écran " if job.get("rives") == "rendu" else "")
        + ("• Luxembourg au Palais-Royal FPV 295 s • visite en plein écran sans chronométrage "
           if job.get("rives") == "visite" else "")
        + ("• Cité, Bourse et République FPV 255 s • rendu hors écran " if job.get("cite") == "rendu" else "")
        + ("• Cité, Bourse et République FPV 255 s • visite en plein écran sans chronométrage "
           if job.get("cite") == "visite" else "")
        + ("• visite sans chronométrage " if job.get("visite") else "")
        + ("• enregistrement MP4 " if job.get("record") else "")
        + (
            (
                "• Acro 4/5/5/4 sur les trois cartes "
                if job.get("acro_course") == 3
                else "• Acro 3/4/4/3 sur les trois cartes "
                if job.get("acro_version") == 2
                else "• Acro 2/3/3/2 sur les trois cartes "
            )
            if job.get("acro")
            else ""
        )
        + ("• hors écran " if job.get("offscreen") else "")
        + job.get("detail", "")
    )


def wait_for(key, seconds):
    end = time.monotonic() + seconds
    previous = None
    while True:
        with lock("etat"):
            job = load(key)
        if not job:
            raise ValueError("Aucune demande.")
        key = job["id"]
        if job["etat"] != previous:
            print(describe(job), flush=True)
            previous = job["etat"]
        if previous == "terminee":
            if __package__:
                from .mesurer_780m import verified_summary
            else:
                from mesurer_780m import verified_summary
            print(verified_summary(job))
            print(ROOT / "runs" / job["bilan"])
            return
        if previous not in ACTIVE:
            raise SystemExit(1)
        if time.monotonic() >= end:
            raise TimeoutError("Délai de lecture écoulé. La demande conserve son état.")
        time.sleep(1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    sub.add_parser(
        "relais", help="relier la session Codex depuis le terminal du ThinkPad"
    ).add_argument("--session")
    sub.add_parser(
        "confirmer", help="répondre au test de liaison depuis Codex"
    ).add_argument("jeton")
    sub.add_parser("refuser", help="signaler un refus avant le démarrage").add_argument(
        "id"
    )
    ask = sub.add_parser("demander", help="demander les deux parcours")
    ask.add_argument("--passes", type=int, choices=(1, 3), default=3)
    checks = ask.add_mutually_exclusive_group()
    checks.add_argument("--prologue", action="store_true", help="comparer les démarrages du lanceur en fenêtre avec et sans vidéo")
    checks.add_argument("--anneaux", action="store_true", help="filmer le prologue hors écran sur la Radeon 780M")
    checks.add_argument("--passeport", action="store_true",
                        help="0.54, passeport et 50 photos, Vulkan Extrême 110 %% plein écran")
    ask.add_argument("--qualification", action="store_true",
                     help="avec --passeport, vérifier quatre trajets en Équilibré et les séquences de luminance")
    ask.add_argument("--guide-passeport", action="store_true",
                     help="avec --passeport, vérifier les huit commandes sur manette physique")
    checks.add_argument("--paris-mystere", action="store_true",
                        help="photographier les 25 vues et contrôler les deux sorties du pont d’Iéna en plein écran Vulkan")
    checks.add_argument("--ma-rue", action="store_true",
                        help="0.48, départ rue Montorgueil, GPS avec / sans / sans / avec mini-carte en plein écran")
    checks.add_argument("--saint-lazare", action="store_true",
                        help="0.47, suivi du train en Sport, comparaison sans puis avec mission en plein écran")
    checks.add_argument("--heure-bleue", action="store_true",
                        help="L’heure bleue, GPS photo, comparaison sans puis avec mission en plein écran")
    checks.add_argument("--navigation-paris", action="store_true",
                        help="0.45, vol libre à Paris avec carte active, Extrême 110 %% plein écran, --sdl-gpu --passes 1")
    checks.add_argument("--sentier-sport", action="store_true",
                        help="0.44, Les Secrets du Sentier en Sport FPV, Extrême 110 %% plein écran, --sdl-gpu --passes 1")
    checks.add_argument("--ventre-sport", action="store_true",
                        help="0.43, Le Ventre de Paris en Sport FPV, Extrême 110 %% plein écran")
    checks.add_argument("--verrieres-sport", action="store_true",
                        help="0.42, Les Trois Verrières en Sport FPV, Extrême 110 %% plein écran, --sdl-gpu --passes 1")
    ask.add_argument("--suite-manette", action="store_true",
                     help="avec --ma-rue --manette, vérifier les cinq derniers boutons sans vol")
    ask.add_argument("--manette", action="store_true",
                     help="test guidé avant --ma-rue ou après --navigation-paris")
    ask.add_argument("--film-verrieres", action="store_true",
                     help="avec --verrieres-sport, enregistrer le tour complet à 60 i/s")
    checks.add_argument("--demarrage", action="store_true",
                        help="trois paires à froid puis à chaud, cache isolé par carte, hors écran")
    checks.add_argument("--vols-longs", action="store_const", const="vols", dest="validation",
                        help=VALIDATION["vols"].replace("%", "%%"))
    ask.add_argument("--quartiers", action="store_true",
                     help="avec --apercus, limiter aux quartiers parisiens et aux rotations sous verrière")
    checks.add_argument("--apercus", action="store_const", const="apercus", dest="validation",
                        help=VALIDATION["apercus"])
    checks.add_argument("--inspection-fpv", action="store_const", const="inspection", dest="validation",
                        help=VALIDATION["inspection"])
    pair = ask.add_mutually_exclusive_group()
    pair.add_argument("--extremes", action="store_true",
                      help="avec --profils, comparer Extrême 125 %% et 150 %%")
    pair.add_argument("--extremes-110", action="store_true", dest="extremes110",
                      help="avec --profils, comparer Extrême 110 %% et 125 %%")
    ask.add_argument("--balanced", action="store_true",
                     help="avec --chrono-gares ou --chrono-boulevards, mesurer Équilibré sans limiteur")
    ask.add_argument("--profils", action="store_true",
                     help="Équilibré / Extrême sur trois cartes sans limiteur, avec --sdl-gpu --passes 1")
    ask.add_argument(
        "--hors-ecran",
        action="store_true",
        help="Acro Vulkan sur texture, sans présentation",
    )
    ask.add_argument(
        "--enregistrer",
        action="store_true",
        help="avec --freestyle, enregistrer les images du jeu et ses sons dans captures/",
    )
    district = ask.add_mutually_exclusive_group()
    district.add_argument(
        "--visite-rivedroite", dest="rivedroite", action="store_const", const="visite",
        help="du pont Neuf à Morland via les Vosges, 5 min 26 à l’écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--rendu-rivedroite", dest="rivedroite", action="store_const", const="rendu",
        help="rive droite hors écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--visite-marais", dest="marais", action="store_const", const="visite",
        help="de République à la place des Vosges, vol FPV de 4 min à l’écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--rendu-marais", dest="marais", action="store_const", const="rendu",
        help="Marais hors écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--chrono-gares", dest="gares", action="store_const", const="chrono",
        help="cinq gares en FPV, plein écran Extrême 110 %%, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--visite-vivienne", dest="vivienne", action="store_const", const="visite",
        help="Vivienne et Colbert aller-retour, 166 s en plein écran, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--chrono-vivienne", dest="vivienne", action="store_const", const="chrono",
        help="chronométrer Vivienne et Colbert en plein écran, Extrême 110 %%, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--visite-boulevards", dest="boulevards", action="store_const", const="visite",
        help="Panoramas, Jouffroy et Verdeau aller-retour, 192 s en plein écran, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--chrono-boulevards", dest="boulevards", action="store_const", const="chrono",
        help="chronométrer les trois passages des Grands Boulevards en plein écran, Extrême 110 %%, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--visite-passages", dest="galeries", action="store_const", const="visite",
        help="Grand-Cerf et Bourg-l’Abbé aller-retour, 96 s en plein écran, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--chrono-passages", dest="galeries", action="store_const", const="chrono",
        help="chronométrer les passages en plein écran, Extrême 110 %%, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--visite-canal", dest="canal", action="store_const", const="visite",
        help="du quai de Jemmapes à Louis Blanc, Extrême 110 %%, 2 min à l’écran, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--chrono-canal", dest="canal", action="store_const", const="chrono",
        help="chronométrer le canal Saint-Martin en plein écran, Extrême 110 %%, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--rendu-canal", dest="canal", action="store_const", const="rendu",
        help="canal Saint-Martin hors écran, Extrême 110 %%, avec --sdl-gpu --passes 1",
    )
    district.add_argument(
        "--visite-chatelet", dest="chatelet", action="store_const", const="visite",
        help="des Halles au pont au Change, vol FPV de 2 min à l’écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--rendu-chatelet", dest="chatelet", action="store_const", const="rendu",
        help="des Halles au pont au Change hors écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--rendu-monuments", dest="monuments", action="store_const", const="rendu",
        help="mesurer le grand tour de Paris hors écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--visite-monuments", dest="monuments", action="store_const", const="visite",
        help="grand tour FPV de 11 min 30 en plein écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--rendu-rives", dest="rives", action="store_const", const="rendu",
        help="mesurer le vol du Luxembourg au Palais-Royal hors écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--visite-rives", dest="rives", action="store_const", const="visite",
        help="vol FPV de 295 s en plein écran sans chronométrage, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--rendu-cite", dest="cite", action="store_const", const="rendu",
        help="mesurer Cité, Bourse et République hors écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--visite-cite", dest="cite", action="store_const", const="visite",
        help="vol FPV de 255 s en plein écran sans chronométrage, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--rendu-coeur", dest="coeur", action="store_const", const="rendu",
        help="mesurer le vol des Halles aux Tuileries hors écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--visite-coeur", dest="coeur", action="store_const", const="visite",
        help="vol FPV de 230 s en plein écran sans chronométrage, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--pompidou",
        action="store_true",
        help="un vol FPV à Beaubourg en plein écran, avec --sdl-gpu --medium --passes 1",
    )
    district.add_argument(
        "--visite-pompidou",
        action="store_true",
        help="visite FPV visible sans chronométrage, avec --sdl-gpu --medium --passes 1",
    )
    ask.add_argument(
        "--freestyle",
        action="store_true",
        help="vol FPV Paris → Perth en plein écran, avec --sdl-gpu --medium --passes 1",
    )
    ask.add_argument(
        "--acro",
        action="store_true",
        help="comparaison FPV 4/5/5/4 sur les trois cartes, avec --sdl-gpu --passes 1",
    )
    ask.add_argument(
        "--mondes",
        action="store_true",
        help="avec --sdl-gpu --medium, mesurer Perth et le lac alpin au lieu de Paris",
    )
    ask.add_argument(
        "--medium",
        action="store_true",
        help="avec --sdl-gpu, profil Moyen, ville et météo dynamiques, TAA et limite à 60 FPS",
    )
    ask.add_argument(
        "--taa", action="store_true", help="activer le filtre temporel avec --sdl-gpu"
    )
    ask.add_argument(
        "--sdl-gpu", action="store_true", help="mesurer le rendu SDL GPU / Vulkan"
    )
    ask.add_argument(
        "--attendre",
        action="store_true",
        help="attendre et vérifier le bilan de cette demande",
    )
    for name in ("etat", "attendre", "annuler"):
        part = sub.add_parser(name)
        part.add_argument("id", nargs="?")
        if name == "attendre":
            part.add_argument("--delai", type=int, default=600)
    opt = parser.parse_args()
    if opt.action == "relais":
        relay(opt.session)
    elif opt.action == "confirmer":
        confirm(opt.jeton)
    elif opt.action == "attendre":
        wait_for(opt.id, opt.delai)
    else:
        if opt.action == "demander":
            if opt.attendre and online() != "confirmé":
                raise ValueError(
                    "Relais non confirmé. Aucune nouvelle demande déposée."
                )
            job = request(
                opt.passes,
                sdl_gpu=opt.sdl_gpu,
                taa=opt.taa,
                medium=opt.medium,
                balanced=opt.balanced,
                verrieres_sport=opt.verrieres_sport,
                ventre_sport=opt.ventre_sport,
                sentier_sport=opt.sentier_sport,
                heure_bleue=opt.heure_bleue,
                saint_lazare=opt.saint_lazare,
                ma_rue=opt.ma_rue,
                prologue=opt.prologue,
                anneaux=opt.anneaux,
                passeport=opt.passeport, guide_passeport=opt.guide_passeport, qualification=opt.qualification,
                paris_mystere=opt.paris_mystere,
                navigation_paris=opt.navigation_paris,
                manette=opt.manette,
                suite_manette=opt.suite_manette,
                film_verrieres=opt.film_verrieres,
                mondes=opt.mondes,
                acro=opt.acro,
                profiles=opt.profils,
                validation=opt.validation,
                quartiers=opt.quartiers,
                startup=opt.demarrage,
                extremes=opt.extremes,
                extremes110=opt.extremes110,
                freestyle=opt.freestyle,
                pompidou=opt.pompidou or opt.visite_pompidou,
                visite=opt.visite_pompidou,
                coeur=opt.coeur,
                cite=opt.cite,
                rives=opt.rives,
                monuments=opt.monuments,
                chatelet=opt.chatelet,
                canal=opt.canal,
                galeries=opt.galeries,
                boulevards=opt.boulevards,
                vivienne=opt.vivienne,
                gares=opt.gares,
                marais=opt.marais,
                rivedroite=opt.rivedroite,
                record=opt.enregistrer,
                offscreen=opt.hors_ecran,
            )
            if opt.attendre:
                lengthy = any(job.get(k) for k in ("monuments", "validation", "film_verrieres"))
                wait_for(job["id"], 1200 if lengthy else 600)
                return
        elif opt.action in ("annuler", "refuser"):
            job = cancel(opt.id, refused=opt.action == "refuser")
        else:
            with lock("etat"):
                job = load(opt.id)
        print("Relais", online(), "•", describe(job))
        if job and job["etat"] == "terminee":
            print(ROOT / "runs" / job["bilan"])


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        raise SystemExit(130)
    except BlockingIOError:
        raise SystemExit("Un relais est déjà actif.")
    except subprocess.CalledProcessError as exc:
        raise SystemExit(
            f"Échec de codex queue (code {exc.returncode}). Relais arrêté."
        )
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as exc:
        raise SystemExit(f"Relais IKAROS interrompu • {exc}") from exc
