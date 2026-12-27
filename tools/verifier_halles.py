"""Verify a halles-v1, pompidou-v1, coeur-v1, cite-v1, rives-v1 or chatelet-v1 / monuments-v1 / marais-v1 / rivedroite-v1 / canal-v1 / galeries-v1 / boulevards-v1 trace against the headless Acro flight.

Use the report and sibling CSV from the same district run
and the matching test's --trace output. No GPU is opened here.
"""

import argparse
import csv
import json
import math
from pathlib import Path
from statistics import fmean

if __package__:
    from .renderer_check import check_renderer
else:
    from renderer_check import check_renderer

SAMPLE = "frame,map,move,seconds,x,y,z,vx,vy,vz,qw,qx,qy,qz,dir_y,gas,pitch,roll,yaw"
COSTS = "ms,physics_ms,record_ms,wait_ms,acquire_ms,work_ms,quality,scale_pct,reflection_pct,walkers,cars"
ZONES = {
    "jardin": ("depart", "promenade", "pelouse", "parvis", "jardin"),
    "forum": ("verriere", "descente", "passerelle", "galerie", "marches"),
    "eustache": ("rosace", "chevet", "fleche", "tour", "facade"),
}
COUNT = 4800
POMPIDOU_ZONES = {
    "piazza": ("depart", "piazza", "vents", "atelier", "retour", "panorama"),
    "forum": ("entree", "forum", "sortie"),
    "chenille": ("chenille", "terrasse"),
    "toit": ("toit", "levage"),
    "technique": ("gaines", "sud"),
    "stravinsky": ("bassin", "saint-merri", "ircam"),
}
POMPIDOU_COUNT = 5400
RIVEDROITE_COUNT = 326 * 60
RIVEDROITE_ZONES = {
    "pontneuf": ("decollage", "pontneuf", "seine", "quai"),
    "megisserie": ("megisserie", "fleurs", "vilmorin", "pepiniere", "gesvres"),
    "miron": ("ville", "baudoyer", "miron", "pignons", "colombages", "ourscamp", "beauvais"),
    "asnier": ("toits", "chalon", "asnier"),
    "sens": ("sens", "forney", "porche", "cour", "tourelle", "parvis"),
    "charlemagne": ("charlemagne", "enceinte", "rempart", "terrain", "sport", "jardins"),
    "village": ("village", "passage", "boutiques", "portique", "saintpaul"),
    "eginhard": ("eginhard", "grille", "fontaine"),
    "vosges": ("francs", "montbrun", "vosges", "laffemas", "mule", "tournelles"),
    "bastille": ("bastille", "juillet", "colonne", "arsenal"),
    "morland": ("morland", "boulevard", "louviers", "jardin", "tour", "halle", "etals", "voutes"),
}
MARAIS_COUNT = 240 * 60
MARAIS_ZONES = {
    "republique": ("depart", "republique", "square"),
    "bretagne": ("bretagne", "marche", "debelleyme"),
    "picasso": ("sale", "jardin", "hotel", "picasso", "thorigny"),
    "carnavalet": ("sevigne", "carnavalet", "roi", "jardins", "galeries"),
    "commerces": ("francs", "temple", "rosiers", "pavee"),
    "saint-paul": ("piste", "paul", "antoine"),
    "sully": ("sully", "porche", "cour", "orangerie"),
    "vosges": ("galerie", "vosges"),
}
VIVIENNE_COUNT = 166 * 60
VIVIENNE_ZONES = {
    "vivienne": ("vivienne", "vivienne-retour"),
    "banque": ("banque",),
    "librairie": ("marches", "marches-retour", "jousseaume"),
    "colbert": ("colbert", "colbert-retour", "colbert-ouest"),
    "rotonde": ("rotonde", "rotonde-retour"),
    "rue": ("petits",),
}
BOULEVARDS_COUNT = 192 * 60
BOULEVARDS_ZONES = {
    "panoramas": ("panoramas", "panoramas-retour"),
    "jouffroy": ("jouffroy", "jouffroy-retour", "jouffroy-nord", "jouffroy-nord-retour"),
    "marches": ("marches", "marches-retour"),
    "verdeau": ("verdeau", "verdeau-retour"),
    "rues": ("boulevard", "boulevard-retour", "bateliere", "bateliere-retour"),
    "extremites": ("saint-marc", "faubourg", "arrivee"),
}
GALERIES_COUNT = 96 * 60
GALERIES_ZONES = {
    "grand-cerf": ("cerf", "cerf-retour"),
    "bourg-abbe": ("bourg", "bourg-retour"),
    "saint-denis": ("denis", "denis-retour"),
    "extremites": ("dussoubs", "palestro", "arrivee"),
}
CANAL_COUNT = 120 * 60
CANAL_ZONES = {
    "arletty": ("depart", "arletty"),
    "recollets": ("ecluses", "recollets"),
    "combat": ("valmy", "combat"),
    "pacome": ("pacome", "louisblanc"),
}
CHATELET_COUNT = 120 * 60
CHATELET_ZONES = {
    "forum": ("depart", "canopee", "lescot"),
    "innocents": ("innocents", "denis", "ferronnerie"),
    "gare": ("navarre", "opportune", "rivoli"),
    "place": ("chatelet", "ville", "palmier", "pont"),
}
MONUMENTS_COUNT = 690 * 60
MONUMENTS_ZONES = {
    "luxembourg": ("luxembourg", "latin"),
    "michel": ("michel", "chimeres", "archange", "pont-michel"),
    "chapelle": ("justice", "chapelle", "chevet", "fleche"),
    "seine": ("seine",),
    "auxerrois": ("auxerrois", "beffroi"),
    "louvre": ("louvre", "pyramide", "carrousel"),
    "tuileries": ("tuileries", "octogone", "terrasse"),
    "palais": ("palais", "jardin-royal", "victoires"),
    "bourse": ("medicis", "bourse", "fronton", "verriere"),
    "halles": ("mandela", "halles", "eustache", "canopee"),
    "innocents": ("innocents", "lescot"),
    "chatelet": ("victoire", "sphinx"),
    "jacques": ("jacques", "voute", "gargouilles"),
    "beaubourg": ("merri", "stravinsky", "piazza", "forum", "atelier", "chenille", "toit"),
    "turbigo": ("turbigo",),
    "republique": ("lion", "allegories", "marianne"),
}
RIVES_COUNT = 17700
RIVES_ZONES = {
    "luxembourg": ("depart", "voiliers", "jardin"),
    "latin": ("latin",),
    "michel": ("fontaine", "archange"),
    "seine": ("pont-michel", "seine", "louvre"),
    "auxerrois": ("porche", "rosace", "beffroi"),
    "rivoli": ("rivoli",),
    "palais": ("honneur", "orleans"),
    "jardin": ("bassin",),
}
CITE_COUNT = 15300
CITE_ZONES = {
    "chapelle": ("depart", "porche", "rosace", "vitraux", "fleche"),
    "seine": ("seine", "rivoli"),
    "bourse": ("medicis", "rotonde", "fronton", "verriere"),
    "mandela": ("mandela",),
    "turbigo": ("turbigo",),
    "republique": ("place", "lion", "allegories", "marianne"),
}
COEUR_COUNT = 13800
COEUR_ZONES = {
    "halles": ("depart", "canopee", "lescot"),
    "innocents": ("innocents",),
    "beaubourg": ("beaubourg", "chenille", "stravinsky"),
    "tour": ("approche", "parvis", "voute", "clocher", "gargouilles"),
    "chatelet": ("chatelet", "victoire", "sphinx"),
    "seine": ("seine",),
    "louvre": ("louvre",),
    "tuileries": ("jardin", "octogone"),
}


def read_trace(path, columns, count):
    with path.open(newline="") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != columns.split(","):
            raise ValueError(f"Colonnes de vol incorrectes • {path}")
        rows = list(reader)
    if len(rows) != count or any(None in r or None in r.values() for r in rows):
        raise ValueError(f"Trace incomplète • {path}")
    return rows


def summary(rows):
    if not rows:
        raise ValueError("Secteur de vol manquant")

    def values(key):
        return [r[key] for r in rows]

    def percentile(key, p):
        ordered = sorted(values(key))
        pos = (len(ordered) - 1) * p
        i = int(pos)
        return ordered[i] + (ordered[math.ceil(pos)] - ordered[i]) * (pos - i)

    times = values("ms")
    worst = max(rows, key=lambda r: r["ms"])
    return {
        "frames": len(rows),
        "fps": round(1000 / fmean(times), 4),
        "p95": round(percentile("ms", 0.95), 4),
        "p99": round(percentile("ms", 0.99), 4),
        "maximum": round(worst["ms"], 4),
        "worst_frame": worst["frame"],
        "worst_s": round(worst["seconds"], 4),
        "worst_zone": worst["move"],
        "over17": sum(t > 17 for t in times),
        "over20": sum(t > 20 for t in times),
        "under48": sum(t > 1000 / 48 for t in times),
        "p95_work": round(percentile("work_ms", 0.95), 4),
        "physics_mean": round(fmean(values("physics_ms")), 4),
        "scene_min": min(values("scale_pct")),
        "reflection_min": min(values("reflection_pct")),
        "reduced": sum(r["scale_pct"] < 100 for r in rows),
        "walkers_peak": max(values("walkers")),
    }


def verify(report, reference, *, pompidou=False, visite=False, coeur=False, cite=False, rives=False, monuments=False, chatelet=False, marais=False, rivedroite=False, canal=False, galeries=False, boulevards=False, vivienne=False, gares=False, balanced=False):
    if sum((pompidou, coeur, cite, rives, monuments, chatelet, marais, rivedroite, canal, galeries, boulevards, vivienne, gares)) > 1:
        raise ValueError("Choisir un seul parcours")
    if type(balanced) is not bool or (balanced and (visite or not (gares or boulevards))):
        raise ValueError("Équilibré réservé au chronométrage des gares ou des boulevards")
    extreme = not balanced and (canal or galeries or boulevards or vivienne or gares)
    if gares:
        if visite:
            raise ValueError("Mesure des cinq gares uniquement")
        code, name, count = "gares", "Cinq gares", 5400
        zones = {k: (k,) for k in ("nord", "est", "saint-lazare", "montparnasse", "austerlitz")}
    elif vivienne:
        code, name, count, zones = "vivienne", "Vivienne et Colbert", VIVIENNE_COUNT, VIVIENNE_ZONES
    elif boulevards:
        code, name, count, zones = "boulevards", "Panoramas, Jouffroy et Verdeau", BOULEVARDS_COUNT, BOULEVARDS_ZONES
    elif galeries:
        code, name, count, zones = "galeries", "Grand-Cerf et Bourg-l’Abbé", GALERIES_COUNT, GALERIES_ZONES
    elif canal:
        code, name, count, zones = "canal", "Canal Saint-Martin", CANAL_COUNT, CANAL_ZONES
    elif rivedroite:
        code, name, count, zones = "rivedroite", "Rive droite", RIVEDROITE_COUNT, RIVEDROITE_ZONES
    elif marais:
        code, name, count, zones = "marais", "Le Marais", MARAIS_COUNT, MARAIS_ZONES
    elif chatelet:
        code, name, count, zones = "chatelet", "Les Halles et Châtelet", CHATELET_COUNT, CHATELET_ZONES
    elif monuments:
        code, name, count, zones = "monuments", "Grand tour de Paris", MONUMENTS_COUNT, MONUMENTS_ZONES
    elif rives:
        code, name, count, zones = (
            "rives",
            "Luxembourg, Saint-Michel, Auxerrois et Palais-Royal",
            RIVES_COUNT,
            RIVES_ZONES,
        )
    elif cite:
        code, name, count, zones = (
            "cite",
            "Cité, Bourse et République",
            CITE_COUNT,
            CITE_ZONES,
        )
    elif coeur:
        code, name, count, zones = "coeur", "Cœur de Paris", COEUR_COUNT, COEUR_ZONES
    elif pompidou:
        code, name, count, zones = (
            "pompidou",
            "Centre Pompidou",
            POMPIDOU_COUNT,
            POMPIDOU_ZONES,
        )
    else:
        code, name, count, zones = "halles", "Les Halles", COUNT, ZONES
    meta = {}
    for line in report.read_text().splitlines():
        key, sep, value = line.partition(" = ")
        if not sep or not value or key in meta:
            raise ValueError("Rapport de vol invalide")
        meta[key] = value
    check_renderer(meta.get("Renderer", ""), "AMD Radeon 780M Graphics")
    if meta.get("Driver", "").lower() not in ("radv", "mesa radv"):
        raise ValueError("Pilote RADV requis")
    if meta.get("Present") not in ("offscreen", "immediate"):
        raise ValueError("Mode de présentation inconnu")
    offscreen = meta["Present"] == "offscreen"
    if (gares or galeries or boulevards or vivienne) and offscreen:
        raise ValueError("Passages en plein écran uniquement")
    expected = {
        "API": "vulkan",
        "Video driver": "wayland",
        "Protocol": f"{code}-v1",
        "Site": "1" if gares else "50" if vivienne else "47" if boulevards else "45" if galeries else "44" if canal else "11" if rivedroite else "24" if marais else "30" if (rives or monuments) else "23" if cite else "22" if pompidou else "21",
        "Map": "Paris / " + name,
        "Camera": "fpv",
        "Mode": "Acro",
        "Resolution": "1920 x 1200",
        "Temporal AA": "on",
        "MSAA": "4",
        "Frame cap": "60",
        "Fullscreen": "no" if offscreen else "yes",
        "Profile": "medium",
        "FOV": "78",
        "Mount": "8",
        "Weather": "clear",
        "Lighting": "day",
        "Dynamic city": "on",
        "Warmup": "72",
        "Ticks per frame": "8",
        "Frames": str(count),
    }
    if gares:
        expected["Station warmups"] = "5 x 72"
        for zone in zones:
            if not 0 < int(meta.get("Train frames " + zone, 0)) <= 1080:
                raise ValueError(f"Rames absentes ou décompte invalide • {zone}")
    if balanced:
        expected.update({"Protocol": f"{code}-balanced-v1", "Profile": "balanced", "Frame cap": "0",
                         "Internal": "adaptive", "Reflection": "adaptive", "Shadow": "1536",
                         "Timing": "host intervals including simulation and final GPU wait"})
    if extreme:
        expected.update({"Profile": "extreme110", "Frame cap": "0", "Internal": "2112 x 1320",
                         "Reflection": "2112 x 1320", "Shadow": "3072"})
    if visite:
        if not (pompidou or coeur or cite or rives or monuments or chatelet or marais or rivedroite or extreme) or offscreen:
            raise ValueError("Visite FPV en plein écran uniquement")
        expected.update(Protocol=f"{code}-visite-v1", Timing="none")
    for k, v in expected.items():
        if meta.get(k) != v:
            raise ValueError(f"Profil incompatible • {k}")
    cpu = read_trace(reference, SAMPLE, count)
    if visite:
        if "Mean FPS" in meta or not 0 <= int(meta.get("Focused frames", -1)) <= count:
            raise ValueError("Rapport de visite incorrect")
        if report.with_suffix(".csv").read_bytes() != reference.read_bytes():
            raise ValueError("La visite diffère du vol CPU")
        legs = {leg: 0 for group in zones.values() for leg in group}
        for i, frame in enumerate(cpu):
            if (
                frame["map"] != "Paris"
                or frame["frame"] != str(i)
                or frame["move"] not in legs
                or any(
                    not math.isfinite(float(frame[k])) for k in SAMPLE.split(",")[3:]
                )
                or not abs(float(frame["seconds"]) - (i + 1) / 60) < 1.0e-6
            ):
                raise ValueError(f"Image de visite incorrecte • {i}")
            legs[frame["move"]] += 1
        if not all(legs.values()):
            raise ValueError("Visite incomplète")
        return {
            "profile": meta,
            "frames": count,
            "legs": legs,
            "zones": {k: sum(legs[s] for s in g) for k, g in zones.items()},
        }
    frames = read_trace(report.with_suffix(".csv"), SAMPLE + "," + COSTS, count)
    for i, (r, ref) in enumerate(zip(frames, cpu, strict=True)):
        if (
            r["frame"] != str(i)
            or r["map"] != "Paris"
            or any(r[k] != ref[k] for k in ("frame", "map", "move"))
        ):
            raise ValueError(f"Trajet incorrect • image {i}")
        for k in SAMPLE.split(",")[3:]:
            a, b = float(r[k]), float(ref[k])
            if not math.isfinite(a) or not abs(a - b) <= 1.0e-5:
                raise ValueError(f"Écart avec la physique CPU • image {i} • {k}")
            r[k] = a
        r["frame"] = i
        for k in COSTS.split(","):
            r[k] = float(r[k]) if k.endswith("_ms") or k == "ms" else int(r[k])
            if not math.isfinite(r[k]) or r[k] < 0:
                raise ValueError(f"Mesure négative ou non finie • image {i}")
        if (
            abs(r["seconds"] - (i + 1) / 60) > 1.0e-6
            or r["ms"] <= 0
            or (not (extreme or balanced) and r["ms"] < 1000 / 60 - 0.05)
            or (balanced and abs(r["record_ms"] + r["wait_ms"] - r["work_ms"]) > 0.0001)
            or (balanced and (i == 0 or (gares and i % 1080 == 0))
                and (r["quality"], r["scale_pct"], r["reflection_pct"]) != (1, 100, 100))
            or r["quality"] not in ((2,) if extreme else (0, 1, 2))
            or (r["scale_pct"], r["reflection_pct"]) not in (
                ((110, 110),) if extreme else ((100, 100), (100, 90), (90, 90), (70, 70))
            )
            or (r["acquire_ms"] == 0) != offscreen
            or r["wait_ms"] <= 0
            or not 0 < r["physics_ms"] <= r["record_ms"] + 0.001
            or not 0 < r["work_ms"] <= r["ms"] + 0.001
            or r["record_ms"] + r["wait_ms"] + r["acquire_ms"] > r["ms"] + 0.001
        ):
            raise ValueError(f"Trame invalide • image {i}")
    if (
        not abs(
            float(meta.get("Mean FPS", "nan")) - 1000 / fmean(r["ms"] for r in frames)
        )
        < 1.0e-5
    ):
        raise ValueError("Moyenne incohérente")
    if balanced and (
        meta.get("Render scale min") != str(min(r["scale_pct"] for r in frames))
        or meta.get("Reflection scale min") != str(min(r["reflection_pct"] for r in frames))
    ):
        raise ValueError("Échelles adaptatives incompatibles avec la trace")
    groups = {
        k: summary([r for r in frames if r["move"] in parts])
        for k, parts in zones.items()
    }
    if gares and any(g["frames"] != 1080 for g in groups.values()):
        raise ValueError("Passage en gare incomplet")
    if sum(g["frames"] for g in groups.values()) != count:
        raise ValueError("Secteur inconnu")
    legs = {
        leg: summary([r for r in frames if r["move"] == leg])
        for parts in zones.values()
        for leg in parts
    }
    return {"profile": meta, "all": summary(frames), "zones": groups, "legs": legs}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    parser.add_argument("reference", type=Path)
    parser.add_argument("--balanced", action="store_true")
    district = parser.add_mutually_exclusive_group()
    district.add_argument("--pompidou", action="store_true")
    district.add_argument("--visite-pompidou", action="store_true")
    district.add_argument("--chrono-gares", action="store_true")
    district.add_argument("--chrono-vivienne", action="store_true")
    district.add_argument("--visite-vivienne", action="store_true")
    district.add_argument("--chrono-boulevards", action="store_true")
    district.add_argument("--visite-boulevards", action="store_true")
    district.add_argument("--chrono-passages", action="store_true")
    district.add_argument("--visite-passages", action="store_true")
    district.add_argument("--canal", action="store_true")
    district.add_argument("--visite-canal", action="store_true")
    district.add_argument("--rivedroite", action="store_true")
    district.add_argument("--visite-rivedroite", action="store_true")
    district.add_argument("--marais", action="store_true")
    district.add_argument("--visite-marais", action="store_true")
    district.add_argument("--chatelet", action="store_true")
    district.add_argument("--visite-chatelet", action="store_true")
    district.add_argument("--monuments", action="store_true")
    district.add_argument("--visite-monuments", action="store_true")
    district.add_argument("--rives", action="store_true")
    district.add_argument("--visite-rives", action="store_true")
    district.add_argument("--cite", action="store_true")
    district.add_argument("--visite-cite", action="store_true")
    district.add_argument("--coeur", action="store_true")
    district.add_argument("--visite-coeur", action="store_true")
    args = parser.parse_args()
    print(
        json.dumps(
            verify(
                args.report,
                args.reference,
                pompidou=args.pompidou or args.visite_pompidou,
                coeur=args.coeur or args.visite_coeur,
                cite=args.cite or args.visite_cite,
                canal=args.canal or args.visite_canal,
                gares=args.chrono_gares,
                balanced=args.balanced,
                vivienne=args.chrono_vivienne or args.visite_vivienne,
                boulevards=args.chrono_boulevards or args.visite_boulevards,
                galeries=args.chrono_passages or args.visite_passages,
                rivedroite=args.rivedroite or args.visite_rivedroite,
                marais=args.marais or args.visite_marais,
                chatelet=args.chatelet or args.visite_chatelet,
                monuments=args.monuments or args.visite_monuments,
                rives=args.rives or args.visite_rives,
                visite=args.visite_vivienne or args.visite_boulevards or args.visite_passages or args.visite_canal or args.visite_rivedroite or args.visite_marais or args.visite_chatelet or args.visite_pompidou or args.visite_coeur or args.visite_cite or args.visite_rives or args.visite_monuments,
            ),
            ensure_ascii=False,
            indent=2,
        )
    )
