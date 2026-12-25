#!/bin/sh
# Regenerate in an isolated tree. Never writes to src or to the game's build.
set -eu
cd "$(dirname "$0")/.."
root=$PWD
work=$root/.work/phase5-023/gestes
mkdir -p "$work"
cd "$work"
archive=ozz-0.16.0.tar.gz
if [ ! -f "$archive" ]; then
    curl -fsSL --max-time 120 -o "$archive.part" \
      https://codeload.github.com/guillaumeblanc/ozz-animation/tar.gz/refs/tags/0.16.0
    mv "$archive.part" "$archive"
fi
echo "a7a34322344e9d839eaf637bbc463404c6aed3f52583dea95c856fea580c2693  $archive" | sha256sum --check
tar -xzf "$archive" --exclude='*/media' --exclude='*/samples' --exclude='*/test' \
    --exclude='*/howtos' --exclude='*/extern'
cmake -G Ninja -B ozz-build -S ozz-animation-0.16.0 -DCMAKE_BUILD_TYPE=Release \
    -Dozz_build_samples=OFF -Dozz_build_tools=OFF -Dozz_build_howtos=OFF \
    -Dozz_build_tests=OFF -Dozz_build_postfix=OFF
cmake --build ozz-build --target ozz_animation_offline --parallel 3
"${CXX:-c++}" -std=c++20 -Wall -Wextra -O2 -Iozz-animation-0.16.0/include \
    "$root/tools/phase5_gestures.cpp" ozz-build/src/animation/offline/libozz_animation_offline.a \
    ozz-build/src/animation/runtime/libozz_animation.a ozz-build/src/base/libozz_base.a -o phase5_gestures
./phase5_gestures > gesture_curves.inc
sha256sum gesture_curves.inc
cmp gesture_curves.inc "$root/src/gesture_curves.inc"
