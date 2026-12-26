"""Report geometric coverage by footprint centroid, separately from the playable area."""

import csv
import json
from collections import Counter, defaultdict

from .settings import base


def region(x, z):
    # Same union as parisBoundary(). A building can straddle the playable edge.
    if (x - 2048) ** 2 + z * z <= 4000**2:
        return "disk"
    along = max(
        0.0, min(1.0, ((x - 5650) * 1960 + (z - 676) * 319) / (1960**2 + 319**2))
    )
    if (x - 5650 - along * 1960) ** 2 + (z - 676 - along * 319) ** 2 <= 485**2:
        return "extension"
    if (x - 5500) ** 2 + (z - max(-2780, min(-1500, z))) ** 2 <= 604**2:
        return "canal"
    return "scenery"


def summary(out):
    parts = defaultdict(Counter)
    retained = Counter()
    unmatched = Counter()
    pending = []
    for proof in sorted((base / "proof").glob("*.csv")):
        other = json.loads((base / "source" / f"{proof.stem}.other.json").read_text())
        unmatched.update(other.values())
        lost = json.loads(
            (base / "verified" / f"{proof.stem}.excluded.json").read_text()
        )
        with (base / "verified" / proof.name).open(newline="") as f:
            passed = {r["key"]: r for r in csv.DictReader(f)}
        with proof.open(newline="") as f:
            for row in csv.DictReader(f):
                key = row["key"]
                x, z = float(row["x"]), float(row["z"])
                area = region(x, z)
                counts = parts[area]
                if key in passed:
                    result = passed.pop(key)
                    counts["replaced"] += 1
                    counts["new_slope"] += int(
                        result["old"] == "1" and float(result["pitched"]) >= 0.10
                    )
                else:
                    reason = lost.get(key, row["reason"])
                    retained[reason] += 1
                    counts["preserved"] += 1
                    if row["old"] == row["eave"]:
                        counts["preserved_flat"] += 1
                        pending.append(
                            [key, proof.stem, x, z, area, float(row["area"]), reason]
                        )
        if passed:
            raise ValueError(f"{proof.stem}: missing footprint")
    data = {"centroids": dict(parts), "unmatched": unmatched, "retained": retained}
    (out / "coverage.json").write_text(
        json.dumps(data, indent=2, sort_keys=True) + "\n"
    )
    with (out / "preserved-flat.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["key", "sector", "x", "z", "region", "m2", "reason"])
        writer.writerows(sorted(pending, key=lambda r: -r[5]))
    return data
