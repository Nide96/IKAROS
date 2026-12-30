#!/usr/bin/env bash
# Run the pinned 0.54.0 test in an empty directory and retain its synthetic data.
set -euo pipefail
[[ $# == 2 ]]
old=$(realpath "$1")
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy HOME="$tmp"
unset DISPLAY WAYLAND_DISPLAY IKAROS_RESOURCES
test "$(grep -Fxc '    Sandbox profile;' "$old/tests/passport.cpp")" = 1
sed '/^    Sandbox profile;$/d' "$old/tests/passport.cpp" > "$tmp/init.cpp"
c++ -O0 -std=c++20 -I"$old/src" "$tmp/init.cpp" -o "$tmp/init" \
    -pthread -lz $(pkg-config --cflags --libs epoxy sdl3 json-c freetype2 libpng libcurl) -lturbojpeg
mkdir "$2"
(cd "$2" && "$tmp/init")
test -d "$2/local/defis"
