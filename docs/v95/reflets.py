"""Contrôle secondaire, deux passages et trois angles dans le 9e."""

import csv
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "v94"))
from scintillement import measure

if __name__ == "__main__":
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(
        ["vue", "verre", "residu_moyen", "plus_de_8_pct", "gradient_horizontal"]
    )
    for stamp, site in [
        ("1798284148721", "jouffroy"),
        ("1798284324779", "verdeau"),
        ("1798284465046", "jouffroy-nord"),
    ]:
        for mode in ("mask", "blend"):
            out.writerow(
                measure(
                    (Path(f"captures/quartiers-paris-{stamp}/verre-{site}.png"), mode)
                )
            )
