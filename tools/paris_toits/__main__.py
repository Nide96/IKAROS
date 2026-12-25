"""Reproduce the Paris roofs. Run with PYTHONPATH=tools python3 -m paris_toits --help."""

import argparse
from pathlib import Path

from . import settings


def parse(argv=None):
    cli = argparse.ArgumentParser(
        description="Reconstruct, check and stage IKAROS Paris roofs offline."
    )
    cli.add_argument(
        "stage",
        choices=["verify", "build", "audit", "pack"],
        help="verify the inputs, rebuild from raw data, audit existing sectors or repackage them",
    )
    cli.add_argument(
        "--work",
        type=Path,
        default=settings.base,
        help="intermediate files and LiDAR cache",
    )
    cli.add_argument(
        "--original",
        type=Path,
        help="directory of unmodified IKS3 and IKH1 files before the roof pass",
    )
    cli.add_argument(
        "--roofer", type=Path, default=settings.binary, help="Roofer 1.0.0 executable"
    )
    cli.add_argument(
        "--jobs", type=int, default=5, help="threads for Roofer and compression"
    )
    cli.add_argument(
        "--fetch",
        action="store_true",
        help="explicitly download only missing IGN LiDAR tiles in verify or build",
    )
    cli.add_argument(
        "--output", type=Path, help="new staging directory (required except for verify)"
    )
    cli.add_argument(
        "--models",
        type=Path,
        help="reuse pinned CityJSONSeq folders from the measured build instead of running Roofer",
    )
    args = cli.parse_args(argv)
    if args.models and args.stage not in ("build", "verify"):
        cli.error("--models is only supported for build or verify")
    if args.jobs < 1 or args.jobs > 64:
        cli.error("--jobs must be between 1 and 64")
    if args.fetch and args.stage not in ("verify", "build"):
        cli.error("--fetch is only supported for verify and build")
    if args.stage != "verify":
        if not args.output:
            cli.error("supply a new --output directory")
        args.output = args.output.resolve()
        if args.output.exists() or args.output.is_relative_to(settings.ROOT / "assets"):
            cli.error("choose a new destination outside installed assets")
    return args


def main():
    if not __debug__:
        raise RuntimeError("Run without -O so the geometry checks are active")
    args = parse()
    settings.configure(args)
    from . import production

    production.run(args)


if __name__ == "__main__":
    main()
