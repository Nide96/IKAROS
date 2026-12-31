#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy IKAROS_RESOURCES="$PWD"
unset DISPLAY WAYLAND_DISPLAY
"${CXX:-g++}" -std=c++20 -O1 -DNDEBUG -Isrc $(pkg-config --cflags freetype2 libpng json-c) \
    tools/paris_douze/passages.cpp -lcurl -ljson-c -lz -lSDL3 -lfreetype -lpng16 -lturbojpeg -lglm -o "$work/check"
"$work/check"
