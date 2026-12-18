#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/{v2,home,tmp,cache} assets
export TMPDIR="$PWD/.work/tmp" XDG_CACHE_HOME="$PWD/.work/cache" HOME="$PWD/.work/home"
g++ -std=c++20 -O1 -Isrc tools/chassis.cpp -o .work/v2/chassis
.work/v2/chassis > .work/v2/stock.txt
ALSOFT_DRIVERS=null blender -b -noaudio --factory-startup --disable-autoexec --python-exit-code 1 --python tools/airframe.py
