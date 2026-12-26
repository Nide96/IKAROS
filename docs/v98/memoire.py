"""Conserver les compteurs du processus des six démarrages validés par le relais."""

import csv
import re
import sys
from pathlib import Path

dest = Path("captures/paris98")
run = Path("runs")
identifier = sys.argv[1]
assert re.fullmatch("[a-f0-9]{24}", identifier)
summary = (run / f"bilan-demarrage-780m-{identifier}.txt").read_text()
names = re.findall(r"^demarrage-[a-z]+-[a-z]+-[0-9]{13}$", summary, re.MULTILINE)
expected = [(r, t) for r in ("rivoli", "perth", "lac") for t in ("froid", "chaud")]
rows = []
evidence = [identifier, summary]
for name, (route, cache) in zip(names, expected, strict=True):
    text = (run / f"{name}.txt").read_text()
    report = dict(s.split(" = ", 1) for s in text.splitlines())
    assert report["Route"] == route and report["Cache"] == cache
    assert "AMD Radeon 780M Graphics" in report["Renderer"]
    assert report["API"] == "vulkan" and report["Internal"] == "2112x1320"
    assert report["Frames"] == "64" and report["Physics Hz"] == "480"
    samples = int(report["Memory samples to first"])
    assert samples > 1
    evidence.extend([name, text])
    row = {"carte": route, "cache_Mesa": cache, "echantillons": samples}
    row["premiere_image_ms"] = round(int(report["First ns"]) / 1e6, 2)
    for phase in ("peak", "first", "frame64"):
        for key in (
            "VmRSS",
            "VmHWM",
            "RssAnon",
            "memory-vram",
            "resident-vram",
            "memory-gtt",
            "resident-gtt",
            "shared-vram",
            "shared-gtt",
        ):
            val = report.get(f"Memory {phase} {key} KiB")
            row[f"{phase}_{key}_Mio"] = (
                round(int(val) / 1024, 2) if val is not None else ""
            )
    assert row["first_VmHWM_Mio"] >= row["first_VmRSS_Mio"] > 0
    row["pic_RAM_Mio"] = max(row["peak_VmHWM_Mio"], row["peak_VmRSS_Mio"])
    rows.append(row)
    print(
        route,
        cache,
        samples,
        *[
            row.get(k + "_Mio")
            for k in (
                "pic_RAM",
                "first_VmRSS",
                "frame64_VmRSS",
                "peak_memory-vram",
                "peak_resident-vram",
                "first_resident-vram",
                "frame64_resident-vram",
                "peak_memory-gtt",
                "peak_resident-gtt",
            )
        ],
    )
with (dest / "Memoire-780M.csv").open("w") as f:
    writer = csv.DictWriter(f, fieldnames=rows[0].keys(), lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
(dest / "Demarrages-780M.txt").write_text("\n".join(evidence))
