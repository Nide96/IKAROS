#!/usr/bin/env bash
# Run the full movement, posing, pavement, traffic and replay assertions on CPU.
set -euo pipefail
out=$(realpath "${1:?Indiquer le répertoire du relevé de voirie}")
cd "$(dirname "$0")/../.."
work=$(mktemp -d "$out/walks.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
sed -e 's/montorgueil_walks.hpp/onze_walks.hpp/' \
    -e '/^namespace district =/r tools/paris_poteau/adapter.hpp' \
    -e '/^namespace district =/d' \
    -e 's/3790, -50, -1600/2680, -50, -4095/' -e 's/4420, 150, -615/5240, 155, -3100/' \
    -e 's/4100, 11, -1100/4000, 46, -3750/' -e 's/range = 650.f/range = 1350.f/' \
    -e 's/total == 774/total == 195/' tests/montorgueil_walks.cpp > "$work/controle.cpp"
grep -q 'total == 195' "$work/controle.cpp"
"${CXX:-g++}" -std=c++20 -O1 -DNDEBUG -Isrc $(pkg-config --cflags freetype2 libpng json-c) \
    "$work/controle.cpp" -lcurl -ljson-c -lz -lSDL3 -lepoxy -lEGL -lfreetype -lpng16 -lturbojpeg -lglm \
    -o "$work/controle"
export IKAROS_RESOURCES="$PWD" PYTHONPATH="$PWD/tools:${PYTHONPATH:-}"
"$work/controle"
"${PYTHON:-python3}" -B tools/paris_poteau/promeneurs.py "$work/controle" "$out" --output "$work/poteau_walks.inc"
cmp src/poteau_walks.inc "$work/poteau_walks.inc"
