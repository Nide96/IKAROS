"""Offline jobs. Always stage separately from the map used by the game."""

import shutil

from . import ign
from .settings import PACKAGE, ROOT, base, binary, original


def sources(fetch):
    """Require the same tile names, bytes and extents as the measured edition."""
    expected = ign.manifest("aerial.sha256")
    current = {
        str(f.relative_to(ROOT / ".work"))
        for path in ("paris/data", "paris-est/data")
        for pattern in ("rgb-*", "batiment-*.geojson")
        for f in (ROOT / ".work" / path).glob(pattern)
    }
    if set(expected) != current:
        raise ValueError(
            f"Unexpected BD TOPO or orthophoto inventory: {sorted(current ^ set(expected))[:5]}"
        )
    for key, value in expected.items():
        ign.confirm(ROOT / ".work" / key, value)
    if fetch:
        ign.cache.mkdir(exist_ok=True, parents=True)
    enabled = list(ign.tiles(ign.cache, fetch))
    print(
        len(enabled),
        "LiDAR HD tiles checked,",
        len(current),
        "BD TOPO / orthophoto files",
    )
    return enabled


def prepare(keys):
    from . import attachments, blocks, city, convert, grid, lots, match, returns

    # Do not silently mix previous measurements with new geometry.
    folders = [
        "raw",
        "source",
        "source/footprints",
        "returns",
        "work",
        "shapes",
        "selected",
        "proof",
        "recheck",
        "verified",
        "delivery",
    ]
    if any((base / part).exists() for part in folders):
        raise FileExistsError(
            "Use a fresh --work directory for build. For completed sectors use pack or audit."
        )
    for part in folders:
        (base / part).mkdir(parents=True)
    shutil.copyfile(PACKAGE / "galleries.txt", base / "source/galleries.txt")
    blocks.capture()
    lots.run()
    codes = sorted(p.stem for p in city.inputs.glob("*.geojson"))
    needed = set().union(*(city.required(code) for code in codes))
    if len(codes) != 39 or not needed <= set(keys):
        raise ValueError("Missing source sectors or LiDAR neighbours")
    match.Matcher().run(codes)
    attachments.bind()
    for i, j in keys:
        convert.crop((i, j))
        grid.surface(f"{i}_{j}")
        returns.ordered(convert.las(i, j))
    return codes


def models(folder):
    """Check all measured CityJSONSeq files before reusing them."""
    pinned = {}
    for filename, digest in ign.manifest("city.sha256").items():
        source = folder / filename
        code = source.parents[1].name
        ign.confirm(source, digest)
        if code in pinned:
            raise ValueError(f"Duplicate city model {code}")
        pinned[code] = source
    if len(pinned) != 39:
        raise ValueError("Incomplete CityJSONSeq inventory")
    return pinned


def reconstruct(codes, jobs, frozen=None):
    from . import blocks, choose, city, fit, grid, inspect_roofs, install, ortho, refine

    b = blocks.Blocks()
    field = grid.Field()
    for code in codes:
        files = [city.tile(key) for key in sorted(city.required(code))]
        if frozen is not None:
            source = frozen[code]
            result = city.target / code
            needed = {p.stem for p in files}
            complete = source.parents[1] / "ok"
            if set(complete.read_text().splitlines()) != needed:
                raise ValueError(f"{code}: incorrect tile list for measured model")
            (result / "city").mkdir(parents=True)
            shutil.copyfile(source, result / "city" / source.name)
            shutil.copyfile(complete, result / "ok")
        elif not all(p.is_file() for p in files) or not city.run(code, files, jobs):
            raise RuntimeError(f"Incomplete Roofer reconstruction in {code}")
        fit.fit(code)
        choose.choose(code, b, field)
        refine.more(code, b, field)
        inspect_roofs.inspect(code, b)
        ortho.survey(code)
    del b, field
    ready = install.Assign()
    for code in codes:
        ready.bake(code)


def run(args):
    if args.output and args.output.is_relative_to(original):
        raise ValueError("Keep the input map unchanged")
    if args.stage != "audit":
        ign.check_source(original)
    if args.stage in ("verify", "build"):
        frozen = models(args.models) if args.models else None
        if args.stage == "build" and frozen is None and not binary.is_file():
            raise FileNotFoundError(f"Missing Roofer at {binary}")
        keys = sources(args.fetch)
        if args.stage == "verify":
            return
        reconstruct(prepare(keys), args.jobs, frozen)
    from . import audit

    report = args.output if args.stage == "audit" else args.output / "audit"
    audit.audit(report)
    if args.stage == "audit":
        return
    from . import archive, city

    patches = sorted((base / "delivery").glob("*.npz"))
    if {p.stem for p in patches} != {p.stem for p in city.inputs.glob("*.geojson")}:
        raise ValueError("Sector list mismatch")
    archive.bake(
        args.output / "paris", patches, level=8, jobs=args.jobs, original=original
    )
