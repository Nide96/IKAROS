"""Recreate the next sites from the Paris inventory offline.

The authoritative measurements are in paris_reperes.json. Existing Paris
tiles, the eastern Grand Palais model and earlier districts remain intact.
"""

import argparse
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import numpy as np
import shapely as sh
from paris_architecture import ROOT
from paris_beaubourg_frame import Frame
from paris_cite import OLD, SITES
from paris_halles import Overlay, nearby
from paris_industrial import Industrial
from paris_rives import DISTRICTS

PREVIOUS = (*OLD, *SITES, *DISTRICTS)
AREAS = (
    "antin",
    "gervais",
    "sulpice",
    "bourgogne",
    "germain",
    "grace",
    "sorbonne",
    "etienne",
    "arenes",
    "samaritaine",
    "orangerie",
    "chevet",
    "louis",
    "trinite",
    "vincent",
    "lorette",
    "roch",
    "prieure",
    "nicolas",
    "laurent",
    "rouge",
    "galette",
    "tertre",
    "nord",
    "est",
    "lazare",
    "montpar",
    "auster",
    "lafayette",
    "brongniart",
    "branly",
    "canal",
    "observatoire",
    "jussieu",
    "plantes",
    "vosges",
    "monceau",
    "batignolles",
    "champ",
    "temple",
    "beaugrenelle",
    "expo",
    "rex",
    "ima",
    "maillot",
    "maine",
    "arts",
    "denis",
    "martin",
    "quadrige",
    "vendome",
    "dauphine",
    "augustin",
    "bastille",
    "bourbon",
    "chaillot",
    "horloge",
    "hotel",
    "invalides",
    "napoleon",
    "alexandre",
    "sacre",
    "concorde",
)


def controls():
    return json.loads(Path(__file__).with_name("paris_reperes.json").read_text())


def cut(source, patch, place, study):
    # The west rotonde was represented as a separate residential cylinder.
    # Only that cylinder and trees actually inside the new wing are removed.
    if place in ("arts", "denis", "martin", "quadrige"):
        # Constrain the replacement to the legacy model's materials and
        # footprint. An altered base map must fail instead of losing a quay.
        from paris_passages import replace_passage

        replace_passage(source, patch, place, study)
        return
    if place == "alexandre":
        from paris_passages import clear_abutment

        clear_abutment(source, patch, study)
        return
    if place in ("napoleon", "sacre", "concorde"):
        return
    if place == "horloge":
        from paris_horloge import clock_street

        clock_street(source, patch, study)
        return
    if place in (
        "ima",
        "maillot",
        "maine",
        "vendome",
        "augustin",
        "bastille",
        "bourbon",
        "chaillot",
        "hotel",
    ):
        # Independent finish layer over an existing dedicated monument.
        return
    if place in ("champ", "monceau", "batignolles"):
        # Only the terrain and trees change. The existing buildings stay in place.
        return
    if place == "chevet":
        # The east bays enrich the existing Notre-Dame core.
        return
    frame = Frame(*study["frame"])
    plots = [sh.from_wkt(v) for v in study["plots"].values()]
    shell = sh.union_all(plots + [p.simplify(0.33) for p in plots])
    limit = shell.buffer(0.30)
    bounds = limit.buffer(1.37).bounds
    garden = None
    if place == "antin":
        garden = sh.transform(
            sh.union_all(
                [
                    sh.box(-24.4, -71.1, 22.2, 71.1),
                    sh.box(-27.9, -15.4, 0, 15.4),
                    sh.box(20, -51.8, 53, 52.4),
                ]
            ),
            frame.world,
        )
        bounds = garden.bounds
    if place == "canal":
        # In the original map a few trunks stood in the water. Retain the
        # two parallel tree rows on the towpaths and all the street lamps.
        garden = sh.transform(sh.from_wkt(study["reach"]).buffer(1.7), frame.world)
        bounds = limit.union(garden).bounds
    if place == "trinite":
        # Three old trees pierced the rebuilt stairs and central landing.
        garden = sh.transform(sh.box(-14.6, -13.1, -5.3, 13.1), frame.world)
        bounds = limit.union(garden).bounds
    removed = [0, 0, 0, 0]
    for i, layer, detail, size, _, mesh in nearby(source, bounds):
        if not layer:
            continue
        if layer == 3:
            if garden is None:
                continue
            subtract = sh.contains_xy(garden, *mesh[:, [0, 2]].T)
        else:
            if i in patch.structures:
                mesh = patch.building(i)
            pos = mesh["p"].astype(float)
            x, h, z = pos.mean(1).T
            material = mesh["id"][:, 0]
            # Each physical street light has one entry in lamps.ikl. Keep
            # its entire dedicated sector including bases, poles and caps.
            if layer == 2 and np.any(material == 7):
                continue
            # Upper walls, mansards and chimney pots in the original IKS3.
            # Check all three corners to protect the walls of adjoining blocks.
            subtract = sh.contains_xy(limit, x, z)
            if place == "antin":
                subtract &= np.isin(material, (10, 15))
            else:
                subtract &= np.isin(material, (10, 15, 16, 27) if layer == 1 else (0, 8, 24))
                if layer == 2:
                    subtract |= (
                        np.isin(material, (8, 24))
                        & sh.contains_xy(shell.buffer(1.08), x, z)
                        & (h > 13)
                    )
            if place == "rouge" and layer == 2:
                # The former house balconies and striped awnings project
                # 1.7 m past the boulevard frontage above the entrance.
                u, v = frame.local(np.stack([x, z], axis=1)).T
                subtract |= (
                    np.isin(material, (8, 24, 28))
                    & (u > -10.91)
                    & (u < 10.58)
                    & (v > 6.05)
                    & (v < 9.0)
                )
            if place == "galette" and layer == 1:
                subtract |= (material == 0) & sh.contains_xy(limit, x, z)
            if place in ("samaritaine", "montpar", "beaugrenelle") and layer == 1:
                subtract |= (material == 3) & sh.contains_xy(limit, x, z)
            if not subtract.any():
                continue
            vertices = pos[subtract][:, :, ::2]
            # Keep long shared walls of the neighbouring buildings even
            # when their centroid falls in the church's courtyard.
            within = sh.contains_xy(
                shell.buffer(2.36 if place == "rouge" and layer == 2 else 1.64),
                *vertices.transpose(2, 0, 1),
            ).all(axis=1)
            subtract[subtract] = within
        if not subtract.any():
            continue
        removed[layer] += int(subtract.sum())
        if i in patch.structures:
            patch.rebuild_structure(i, mesh[~subtract])
        else:
            patch.replace(i, len(mesh), size, layer, detail, mesh[~subtract])
    expected = {
        "antin": [0, 46, 0, 32],
        "gervais": [0, 360, 108, 0],
        "sulpice": [0, 467, 92, 0],
        "bourgogne": [0, 105, 0, 0],
        "germain": [0, 575, 76, 0],
        "grace": [0, 388, 124, 0],
        "sorbonne": [0, 205, 44, 0],
        "etienne": [0, 221, 12, 0],
        "arenes": [0, 110, 12, 0],
        "samaritaine": [0, 3410, 128, 0],
        "orangerie": [0, 209, 0, 0],
        "louis": [0, 98, 12, 0],
        "trinite": [0, 288, 72, 3],
        "vincent": [0, 138, 124, 0],
        "lorette": [0, 123, 12, 0],
        "roch": [0, 2269, 80, 0],
        "prieure": [0, 452, 76, 0],
        "nicolas": [0, 220, 12, 0],
        "laurent": [0, 230, 14, 0],
        "rouge": [0, 374, 96, 0],
        "galette": [0, 65, 0, 0],
        "tertre": [0, 211, 52, 0],
        "nord": [0, 1005, 160, 0],
        "est": [0, 1056, 288, 0],
        "lazare": [0, 308, 148, 0],
        "montpar": [0, 566, 68, 0],
        "auster": [0, 164, 160, 0],
        "lafayette": [0, 202, 62, 0],
        "brongniart": [0, 1218, 0, 0],
        "branly": [0, 453, 318, 0],
        "canal": [0, 2, 0, 9],
        "observatoire": [0, 198, 108, 0],
        "jussieu": [0, 1422, 704, 0],
        "plantes": [0, 303, 152, 0],
        "vosges": [0, 1739, 1160, 0],
        "monceau": [0, 0, 0, 0],
        "batignolles": [0, 0, 0, 0],
        "champ": [0, 0, 0, 0],
        "temple": [0, 28, 0, 0],
        "beaugrenelle": [0, 524, 0, 0],
        "expo": [0, 382, 168, 0],
        "rex": [0, 98, 72, 0],
        "ima": [0, 0, 0, 0],
        "maillot": [0, 0, 0, 0],
        "maine": [0, 0, 0, 0],
        "arts": [0, 0, 0, 0],
        "denis": [0, 0, 0, 0],
        "martin": [0, 0, 0, 0],
        "quadrige": [0, 0, 0, 0],
        "vendome": [0, 0, 0, 0],
        "dauphine": [0, 2198, 332, 0],
        "augustin": [0, 0, 0, 0],
        "bastille": [0, 0, 0, 0],
        "bourbon": [0, 0, 0, 0],
        "chaillot": [0, 0, 0, 0],
        "horloge": [0, 0, 0, 0],
        "hotel": [0, 0, 0, 0],
        "invalides": [0, 363, 688, 0],
        "napoleon": [0, 0, 0, 0],
        "alexandre": [0, 0, 0, 0],
        "sacre": [0, 0, 0, 0],
        "concorde": [0, 0, 0, 0],
    }
    if removed != expected[place]:
        raise ValueError(f"{place}: unexpected cut counts {removed}")
    print(place, "base records removed per layer", removed)


def reconstruct(source, output, study):
    from paris_dauphine import Triangle
    from paris_juillet import Opera
    from paris_palais import Deputes
    from paris_hotel import Mairie
    from paris_inval_cour import Honneur
    from paris_butte import Paliers
    from paris_place_concorde import Concorde
    from paris_antin import palace
    from paris_eglises import gervais, sulpice
    from paris_clochers import bourgogne, germain
    from paris_coupoles import grace, sorbonne
    from paris_etienne import etienne
    from paris_lutece import Arena
    from paris_sorbonne import Cour
    from paris_samaritaine import samaritaine
    from paris_orangerie import orangerie
    from paris_chevet import chevet

    from paris_ile import louis
    from paris_trinite import trinite
    from paris_portiques import vincent, lorette
    from paris_roch import roch
    from paris_prieure import prieure
    from paris_nefs import nicolas, laurent

    from paris_montmartre import rouge, galette
    from paris_tertre import Place, tertre

    from paris_quais import RailBed
    from paris_atlantique import adjust_garden
    from paris_gares import nord, est
    from paris_lazare import lazare
    from paris_atlantique import montpar
    from paris_auster import auster

    from paris_lafayette import lafayette
    from paris_brongniart import brongniart
    from paris_branly import branly
    from paris_canal import Pound, canal
    from paris_plantes import Esplanade, Forecourt
    from paris_jardins import landscape
    from paris_vosges import Royal

    from paris_campus import observatoire, jussieu
    from paris_plantes import plantes
    from paris_vosges import vosges

    from paris_jardins import monceau, batignolles, champ, temple

    from paris_front import beaugrenelle, expo
    from paris_rex import rex
    from paris_modernes import ima, maillot, maine

    from paris_arts import arts
    from paris_portes import denis, martin, quadrige
    from paris_octogone import vendome
    from paris_dauphine import dauphine

    from paris_augustin import augustin
    from paris_juillet import bastille
    from paris_palais import bourbon, chaillot
    from paris_horloge import horloge
    from paris_hotel import hotel

    from paris_inval_cour import invalides
    from paris_napoleon import napoleon

    from paris_alexandre import alexandre
    from paris_alexandre_quais import Berges
    from paris_butte import sacre
    from paris_place_concorde import concorde

    after = [name + ".ikh" for name in PREVIOUS]
    output.mkdir(exist_ok=True, parents=True)
    for name, build in zip(
        AREAS,
        (
            palace,
            gervais,
            sulpice,
            bourgogne,
            germain,
            grace,
            sorbonne,
            etienne,
            None,
            samaritaine,
            orangerie,
            chevet,
            louis,
            trinite,
            vincent,
            lorette,
            roch,
            prieure,
            nicolas,
            laurent,
            rouge,
            galette,
            tertre,
            nord,
            est,
            lazare,
            montpar,
            auster,
            lafayette,
            brongniart,
            branly,
            canal,
            observatoire,
            jussieu,
            plantes,
            vosges,
            monceau,
            batignolles,
            champ,
            temple,
            beaugrenelle,
            expo,
            rex,
            ima,
            maillot,
            maine,
            arts,
            denis,
            martin,
            quadrige,
            vendome,
            dauphine,
            augustin,
            bastille,
            bourbon,
            chaillot,
            horloge,
            hotel,
            invalides,
            napoleon,
            alexandre,
            sacre,
            concorde,
        ),
        strict=True,
    ):
        site = study[name]
        patch = Overlay(source, after=after)
        cut(source, patch, name, site)
        model = Industrial(Frame(*site["frame"]).world)
        h = {k: a[3] for k, a in site["controls"].items()}
        h["street"] = site["controls"]["street"][1]
        if name in ("nord", "est", "lazare", "montpar"):
            rail = RailBed(name, site)
            rail.pack(source, patch)
            h["rail"] = rail.level
        if name == "montpar":
            h["garden"] = site["controls"]["court_garden"][1]
            adjust_garden(source, patch, site)
        if name == "auster":
            h["court_rail"] = site["controls"]["court_rail"][1]
        if name == "canal":
            Pound(site).pack(source, patch)
        if "pools" in site:
            landscape(source, patch, model, name, site)
        if name in ("plantes", "vosges"):
            gardens = (Esplanade if name == "plantes" else Royal)(site)
            additions = (
                [Forecourt(site, k) for k in ("hall", "serres")] if name == "plantes" else []
            )
            gardens.pack(source, patch, *additions)
            for part in (gardens, *additions):
                part.plant(source, patch)
        if name == "jussieu":
            deck = Forecourt(site, "campus")
            deck.pack(source, patch)
            deck.plant(source, patch)
        if name == "sorbonne":
            court = Cour(site)
            court.pack(source, patch)
            court.model(model)
            h["court_upper"] = court.top
        if name in ("bastille", "bourbon"):
            court = (Opera if name == "bastille" else Deputes)(site)
            court.pack(source, patch)
            court.plant(source, patch)
        if name == "alexandre":
            north, south = Berges(site, -1), Berges(site, 1)
            north.pack(source, patch, south)
            north.replant(source, patch)
            north.model(model)
            south.model(model)
        if name in ("sacre", "concorde"):
            plaza = (Paliers if name == "sacre" else Concorde)(site)
            plaza.pack(source, patch)
            plaza.plant(source, patch)
        if name == "invalides":
            court = Honneur(site)
            court.pack(source, patch)
            court.plant(source, patch)
        if name == "hotel":
            outside, inside = Mairie(site), Mairie(site, True)
            outside.pack(source, patch, inside)
            outside.plant(source, patch)
        if name == "dauphine":
            place = Triangle(site)
            place.pack(source, patch)
            place.plant(source, patch)
        if name == "tertre":
            plaza = Place(site)
            plaza.pack(source, patch)
            plaza.plant(source, patch)
        if name == "arenes":
            arena = Arena(site)
            arena.pack(source, patch)
            arena.plant(source, patch)
            arena.model(model)
        elif "pools" in site or name in (
            "rouge",
            "galette",
            "tertre",
            "lafayette",
            "branly",
            "canal",
            "observatoire",
            "jussieu",
            "plantes",
            "vosges",
            "beaugrenelle",
            "expo",
            "rex",
            "ima",
            "maillot",
            "maine",
            "arts",
            "vendome",
            "dauphine",
            "horloge",
            "hotel",
            "invalides",
            "sacre",
        ):
            build(model, h, site)
        else:
            build(model, h)
        # Subdivide large rail sectors at a finer interval to refill every
        # old structure slot without empty meshes or dummy triangles.
        patch.add(model, 1320 if name in ("montpar", "auster") else 3750)
        path = output / (name + ".ikh")
        patch.save(path)
        after.append(path.resolve())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    source = args.root.resolve()
    target = (args.output or source).resolve()
    target.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=target) as temp:
        reconstruct(source, Path(temp), controls())
        for name in AREAS:
            (Path(temp) / (name + ".ikh")).replace(target / (name + ".ikh"))
