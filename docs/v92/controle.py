"""Rejouer les alertes entre les calques 116 et 120."""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "v90"))
from controle import main

if __name__ == "__main__":
    main(HERE.parent / "v91/alertes.csv", HERE / "alertes.csv")
