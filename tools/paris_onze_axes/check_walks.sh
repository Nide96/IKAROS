#!/usr/bin/env bash
# Keep the existing movement, foot, obstacle, impact and replay assertions.
# Restrict the shared visitor to the 11th and check adjacent poses at 60 Hz.
set -euo pipefail
out=$(realpath "${1:?Indiquer le répertoire du relevé de voirie}")
cd "$(dirname "$0")/../.."
work=$(mktemp -d "$out/walks.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
sed -e 's/montorgueil_walks.hpp/onze_walks.hpp/' \
    -e '/^namespace district =/r tests/onze_walks_adapter.hpp' \
    -e '/^namespace district =/d' \
    -e '/^    constexpr F centre/i\    district::checkPromenadeFrames();' \
    -e 's/3790, -50, -1600/5750, -50, -1100/' -e 's/4420, 150, -615/7250, 150, 760/' \
    -e 's/4100, 11, -1100/6500, 11, -150/' -e 's/range = 650.f/range = 1200.f/' \
    -e 's/total == 774/total == 427/' tests/montorgueil_walks.cpp > "$work/controle.cpp"
grep -q 'district::checkPromenadeFrames();' "$work/controle.cpp"
grep -q 'total == 427' "$work/controle.cpp"
"${CXX:-g++}" -std=c++20 -O1 -DNDEBUG -Isrc $(pkg-config --cflags freetype2 libpng json-c) \
    "$work/controle.cpp" -lcurl -ljson-c -lz -lSDL3 -lepoxy -lEGL -lfreetype -lpng16 -lturbojpeg -lglm \
    -o "$work/controle"
export IKAROS_RESOURCES="$PWD" PYTHONPATH="$PWD/tools:${PYTHONPATH:-}"
"$work/controle"
"${PYTHON:-python3}" -B tools/paris_onze_axes/walks.py "$work/controle" "$out" --output "$work/onze_walks.inc"
cmp src/onze_walks.inc "$work/onze_walks.inc"
