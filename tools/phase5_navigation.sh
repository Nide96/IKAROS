#!/usr/bin/env bash
# Reproduce the four paths without touching the application build or its sources.
set -euo pipefail
cd "$(dirname "$0")/.."
work=.work/phase5-023/navigation
archive="$work/recast-v1.6.0.tar.gz"
source_dir="$work/recastnavigation-1.6.0"
build="$work/build"
hash=d48ca0121962fa0639502c0f56c4e3ae72f98e55d88727225444f500775c0074

if [[ ! -f "$archive" ]]; then
    echo "Missing $archive. See docs/v68/navigation.md for the pinned upstream URL." >&2
    exit 1
fi
printf '%s  %s\n' "$hash" "$archive" | sha256sum --check
tar -xzf "$archive" -C "$work"
cmake -S "$source_dir" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.10 -DRECASTNAVIGATION_TESTS=OFF \
    -DRECASTNAVIGATION_DEMO=OFF -DRECASTNAVIGATION_EXAMPLES=OFF
cmake --build "$build" --parallel 3 --target Recast DetourCrowd

flags=(-std=c++20 -O2 -Wall -Wextra -Wpedantic -Isrc)
"${CXX:-c++}" "${flags[@]}" -I"$source_dir/Recast/Include" -I"$source_dir/Detour/Include" \
    -I"$source_dir/DetourCrowd/Include" tools/phase5_navigation.cpp "$build/Recast/libRecast.a" \
    "$build/DetourCrowd/libDetourCrowd.a" "$build/Detour/libDetour.a" -lz -o "$work/phase5_navigation"
unset IKAROS_RESOURCES
"$work/phase5_navigation" "$work/terrace_paths.inc" | tee "$work/generation.log"
cmp "$work/terrace_paths.inc" src/terrace_paths.inc
sha256sum src/terrace_paths.inc
"${CXX:-c++}" "${flags[@]}" tests/terrace_paths.cpp -lz -o "$work/terrace_paths_test"
"$work/terrace_paths_test" | tee "$work/check.log"
