"""Upper storeys and chimney stacks on the main streets of the 12th."""

from pathlib import Path
import sys
from paris_douze_axes.sector import BOX, ROOT, prior, within, rows
from paris_onze.upper import generate

if __name__ == "__main__":
    generate(Path(sys.argv[1]), prior(ROOT), BOX, rows, within, "reuilly.ikh")
