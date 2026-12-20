"""Use the active renderer, including Mesa's driver suffix, to validate reports."""

SOFTWARE = (
    "llvmpipe",
    "softpipe",
    "lavapipe",
    "swrast",
    "software rasterizer",
    "swiftshader",
)


def check_renderer(renderer, expected=None):
    renderer = renderer.strip()
    if not renderer or any(tag in renderer.casefold() for tag in SOFTWARE):
        raise ValueError(f"Moteur logiciel ou inconnu. Mesure refusée ({renderer}).")
    if expected is not None and renderer.partition(" (")[0] != expected:
        raise ValueError(f"GPU actif {renderer}. GPU attendu {expected}.")
