"""Generate a local, self-contained street atlas with optional in-game previews."""

import argparse
import base64
import csv
import json
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
TOOLS = HERE.parents[1] / "tools"
PHOTOS = [
    ("marche", "Rue Montorgueil", "Au marché", 4186.42, -885.4),
    ("escargot", "Rue Montorgueil", "L’Escargot", 4163.18, -782.0),
    ("stohrer", "Rue Montorgueil", "Stohrer", 4191.54, -900.35),
    ("montmartre", "Rue Montmartre", "Rue Montmartre", 4036.28, -923.3),
    ("bachaumont", "Rue Bachaumont", "Bachaumont", 4193.66, -967.74),
    ("portique", "Rue des Petits Carreaux", "Le portique", 4220.75, -1126.1),
    ("metro", "Rue Réaumur", "Métro Sentier", 4236.92, -1113.85),
    ("rex", "Rue Poissonnière", "Le Grand Rex", 4275.1, -1511.46),
]


def read(name):
    return json.loads((TOOLS / f"paris_sentier{name}.json").read_text())


CULTURE = [
    ("egypte", "Rue des Petits Carreaux", "Petite Égypte", 4217.31, -1168.25),
    ("ici", "Boulevard Poissonnière", "Ici Librairie", 3972.62, -1562.77),
    ("varietes", "Boulevard Montmartre", "Théâtre des Variétés", 3845.59, -1594.95),
    (
        "boulevard",
        "Boulevard Poissonnière",
        "Max Linder et Nouveautés",
        4042.54,
        -1581.12,
    ),
    ("delamain", "Rue Saint-Honoré", "Delamain", 3390.26, -649.68),
    ("shakespeare", "Rue de la Bûcherie", "Shakespeare and Company", 4193.52, 507.0),
]

PAIRS = [
    ("nord-montorgueil", "Rue Montorgueil", "Marché au crépuscule", 4186.9, -891.6),
    ("nord-mandar", "Rue Mandar", "Rue Mandar", 4060, -956.4),
    ("nord-montmartre", "Rue Montmartre", "Montmartre nord", 3918.2, -1347),
]


def encode(src):
    encoded = subprocess.check_output(
        ["magick", str(src), "-resize", "1440x900>", "-quality", "89", "webp:-"]
    )
    return "data:image/webp;base64," + base64.b64encode(encoded).decode("ascii")


def gallery(path, before):
    if not path:
        return []
    result = []
    for stem, street, name, x, z in PHOTOS:
        result.append([street, name, x, z, encode(path / f"sentier-{stem}.png")])
    for stem, street, name, x, z in CULTURE:
        result.append([street, name, x, z, encode(path / f"culture-{stem}.png")])
    if before:
        for stem, street, name, x, z in PAIRS:
            filename = stem + ".png"
            result.append(
                [street, name, x, z, encode(path / filename), encode(before / filename)]
            )
    return result


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("csv", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--photos", type=Path)
    cli.add_argument("--before", type=Path)
    opt = cli.parse_args()
    with opt.csv.open() as f:
        walks = [
            [
                r["street"],
                *[round(float(r[k]), 2) for k in ("x0", "z0", "x1", "z1")],
                int(r["n"]),
            ]
            for r in csv.DictReader(f)
        ]
    data = {
        "roads": read("")["roads"],
        "shops": [
            [p["street"], *p["at"], p["kind"], p["node"]] for p in read("_etals")
        ],
        "plates": [[p["street"], *p["at"]] for p in read("_plaques")],
        "walks": walks,
        "contacts": json.loads((HERE / "contacts.json").read_text()),
        "culture": CULTURE,
        "photos": gallery(opt.photos, opt.before),
    }
    template = (HERE / "plan.html").read_text()
    payload = json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace(
        "<", r"\u003c"
    )
    opt.out.write_text(template.replace("/*DATA*/null", payload))
