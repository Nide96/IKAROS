import csv
import json
from collections import Counter

import numpy as np

from .blocks import index
from .city import inputs, required, target, tile
from .inspect_roofs import checked
from .quality import load
from .settings import base


def audit(out):
    out.mkdir(exist_ok=False, parents=True)
    stats = Counter()
    family = Counter()
    results = []
    allkeys = set()
    for fp in sorted(inputs.glob("*.geojson")):
        code = fp.stem
        assert {tile(k).stem for k in required(code)} == set(
            (target / code / "ok").read_text().splitlines()
        )
        matched = load(index / (code + ".matched.gz"))
        missing = json.loads((index / (code + ".other.json")).read_bytes())
        selected = load(checked(code))
        actual = json.loads((base / "delivery" / (code + ".json")).read_bytes())
        assert set(actual) == set(selected)
        assert not allkeys.intersection(actual)
        allkeys.update(actual)
        with (base / "verified" / (code + ".csv")).open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        assert set(actual) == {r["key"] for r in rows}
        totals = Counter()
        totals["plots"] = len(matched) + len(missing)
        totals["protected_or_unmatched"] = len(missing)
        totals["replaced"] = len(actual)
        totals["preserved"] = len(matched) - len(actual)
        totals["chimneys"] = sum(row[2] for row in actual.values())
        totals["trim_faces"] = sum(row[3] for row in actual.values())
        with np.load(base / "delivery" / (code + ".npz")) as delivery:
            mx = delivery["mesh"]
        ids = mx["id"][:, 0]
        caps = mx[ids == 10]
        assert np.isfinite(mx["p"]).all() and np.isfinite(mx["uv"]).all()
        assert np.min(caps["n"][:, :, 1]) >= 0
        totals["roof_faces"] = len(caps)
        totals["gable_faces"] = len(mx) - len(caps)
        totals["window_faces"] = int(np.sum((caps["tag"][:, 0] & 112) > 0))
        totals["existing_flat"] = sum(r[2] == r[3] for r in matched.values())
        for row in rows:
            area = float(row["area"])
            n = int(row["samples"])
            before, after = float(row["a"]), float(row["b"])
            assert after <= before + 0.00001
            totals["probes"] += n
            totals["before_total"] += before * n
            totals["after_total"] += after * n
            totals["area_m2"] += area
            totals["old_flat"] += int(row["old"])
            pitch = float(row["pitched"])
            totals["new_slope"] += int(int(row["old"]) and pitch >= 0.10)
            totals["recovered_relief"] += int(
                float(row["pa"]) < 0.25 and float(row["pb"]) >= 0.75
            )
            totals["terraces"] += int(
                float(row["pz"]) < 0.5 and float(row["pb"]) < 0.25
            )
            totals["before_3m"] += int(row["a3"])
            totals["after_3m"] += int(row["b3"])
            family[row["method"]] += 1
            totals[["west", "east", "horizon"][int(row["band"])]] += 1
        stats.update(totals)
        results.append((code, totals))
    assert len(results) == 39 and stats["plots"] == 100577
    summary = dict(stats)
    summary.update(
        methods=family,
        mean_before=stats["before_total"] / stats["probes"],
        mean_after=stats["after_total"] / stats["probes"],
    )
    (out / "bilan.json").write_text(
        json.dumps(summary, indent=2, sort_keys=True) + "\n"
    )
    with (out / "secteurs.csv").open("w") as f:
        fields = [
            "sector",
            "plots",
            "protected_or_unmatched",
            "replaced",
            "preserved",
            "old_flat",
            "new_slope",
            "recovered_relief",
            "terraces",
            "chimneys",
            "probes",
            "mae_before_m",
            "mae_after_m",
        ]
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        for code, counts in results:
            record = {k: counts[k] for k in fields}
            record.update(
                sector=code,
                mae_before_m=round(
                    counts["before_total"] / max(1, counts["probes"]), 4
                ),
                mae_after_m=round(counts["after_total"] / max(1, counts["probes"]), 4),
            )
            writer.writerow(record)
    from .coverage import summary as survey_coverage

    locations = survey_coverage(out)
    for field in ("replaced", "preserved", "new_slope"):
        assert sum(r[field] for r in locations["centroids"].values()) == stats[field]
    assert sum(locations["unmatched"].values()) == stats["protected_or_unmatched"]
    assert sum(locations["retained"].values()) == stats["preserved"]
    print(summary)
    return summary
