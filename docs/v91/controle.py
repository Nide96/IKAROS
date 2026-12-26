"""Rejouer les alertes entre les calques 112 et 116."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "v90"))
from controle import main

if __name__ == "__main__":
    main(HERE.parent / "v90/alertes.csv", HERE / "alertes.csv")
