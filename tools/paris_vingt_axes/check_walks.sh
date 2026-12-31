#!/usr/bin/env bash
# Run the full movement, posing, pavement, traffic and replay assertions on CPU.
set -euo pipefail
out=$(realpath "${1:?Indiquer le répertoire du relevé de voirie}")
cd "$(dirname "$0")/../.."
work=$(mktemp -d "$out/walks.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
sed -e 's/montorgueil_walks.hpp/onze_walks.hpp/' \
    -e '/^namespace district =/r tools/paris_vingt_axes/adapter.hpp' \
    -e '/^namespace district =/d' \
    -e 's/3790, -50, -1600/6270, -50, -2000/' -e 's/4420, 150, -615/8450, 150, 1210/' \
    -e 's/4100, 11, -1100/7425, 48, -450/' -e 's/range = 650.f/range = 1720.f/' \
    -e 's/total == 774/total == 209/' tests/montorgueil_walks.cpp > "$work/controle.cpp"
grep -q 'total == 209' "$work/controle.cpp"
"${CXX:-g++}" -std=c++20 -O1 -DNDEBUG -Isrc $(pkg-config --cflags freetype2 libpng json-c) \
    "$work/controle.cpp" -lcurl -ljson-c -lz -lSDL3 -lepoxy -lEGL -lfreetype -lpng16 -lturbojpeg -lglm \
    -o "$work/controle"
export IKAROS_RESOURCES="$PWD" PYTHONPATH="$PWD/tools:${PYTHONPATH:-}"
"$work/controle"
"${PYTHON:-python3}" -B tools/paris_vingt_axes/promeneurs.py "$work/controle" "$out" --output "$work/vingt_walks.inc"
cmp src/vingt_walks.inc "$work/vingt_walks.inc"
