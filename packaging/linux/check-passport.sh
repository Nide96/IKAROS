#!/usr/bin/env bash
# Read the actual packaged launcher twice, without a display or the user's profile.
# Optional arg 2 contains a complete 0.54 test profile, arg 3 its expected status.
set -euo pipefail
launcher=$(realpath "$1")
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export HOME=$tmp XDG_DATA_HOME="$tmp/data" SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
unset DISPLAY WAYLAND_DISPLAY IKAROS_RESOURCES
status() { "$launcher" --menu --passport-status; }
status > "$tmp/empty"
grep -Fq ' | 0/73 | 0 | 0 0 0' "$tmp/empty"
test "$(wc -l < "$tmp/empty")" = 22
test "$(tail -n +2 "$tmp/empty" | cut -d' ' -f1 | sort -u | wc -l)" = 21
for course in tuileries cathedrale; do
    grep -Fxq "$course-sport-v1 0 0 0" "$tmp/empty"
    "$launcher" "--$course" --help > "$tmp/menu"
    grep -Fq -- "--$course" "$tmp/menu"
done
head -1 "$tmp/empty"
if [[ $# == 3 ]]; then
    profile=$XDG_DATA_HOME/ikaros
    cp -a "$2/." "$profile/"
    hash() { (cd "$profile" && find . -type f -print0 | sort -z | xargs -0 sha256sum); }
    hash > "$tmp/before"
    for pass in 1 2; do
        status > "$tmp/status"
        grep -Fq ' | 71/73 | 5 | ' "$tmp/status"
        head -20 "$tmp/status" | sed '1s@71/73@71/71@' > "$tmp/legacy"
        diff -u "$3" "$tmp/legacy"
        hash > "$tmp/after"
        cmp "$tmp/before" "$tmp/after"
    done
    head -1 "$tmp/status"
fi
