#!/usr/bin/env bash
# Check an empty profile and a synthetic 0.54 profile without a display.
# Usage: check-passport.sh <AppRun|--flatpak> profile-directory [expected-status]
set -euo pipefail
[[ $# == 2 || $# == 3 ]] || exit 2
fixture=$(cd "$(dirname "$0")/fixtures" && pwd -P)
if [[ $1 == --flatpak ]]; then
    id=io.github.Nide96.IKAROS
    # This directory is already mounted inside our Flatpak. Do not grant
    # additional filesystem access or use the real ikaros profile.
    data="$HOME/.var/app/$id/data"
    mkdir -p "$data"
    tmp=$(mktemp -d "$data/qa-passport.XXXXXXXX")
    launch() {
        flatpak run --user --command=sh "$id" -ec '
            export XDG_DATA_HOME="$XDG_DATA_HOME/$1/data"
            shift
            exec /app/bin/ikaros "$@"
        ' sh "${tmp##*/}" "$@"
    }
else
    launcher=$(realpath "$1")
    tmp=$(mktemp -d)
    launch() {
        HOME="$tmp" XDG_DATA_HOME="$tmp/data" "$launcher" "$@"
    }
fi
trap 'rm -rf -- "$tmp"' EXIT
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
unset DISPLAY WAYLAND_DISPLAY IKAROS_RESOURCES
profile="$tmp/data/ikaros"
source_dir=$(realpath "$2")
expected=${3:-$fixture/0.54.txt}
[[ -d $source_dir/local && -d $source_dir/captures && -s $expected ]]
hash() { (cd "$profile" && find . -type f -print0 | sort -z | xargs -0 sha256sum); }
status() {
    launch --menu --passport-status > "$tmp/status"
    test "$(wc -l < "$tmp/status")" = 22
    test "$(tail -n +2 "$tmp/status" | cut -d' ' -f1 | sort -u | wc -l)" = 21
    for course in tuileries cathedrale; do
        grep -Fxq "$course-sport-v1 0 0 0" "$tmp/status"
    done
    test -s "$profile/flight.cfg"
}
status
grep -Fq ' | 0/73 | 0 | 0 0 0' "$tmp/status"
cp "$tmp/status" "$tmp/empty"
hash > "$tmp/initial"
status
cmp "$tmp/empty" "$tmp/status"
hash > "$tmp/reopened"
cmp "$tmp/initial" "$tmp/reopened"
head -1 "$tmp/empty"
for course in tuileries cathedrale; do
    launch "--$course" --help > "$tmp/menu"
    grep -Fq -- "--$course" "$tmp/menu"
done
cp -a "$source_dir/." "$profile/"
hash > "$tmp/before"
for pass in 1 2; do
    status
    grep -Fq ' | 71/73 | 5 | ' "$tmp/status"
    head -20 "$tmp/status" | sed '1s@71/73@71/71@' > "$tmp/legacy"
    diff -u "$expected" "$tmp/legacy"
    hash > "$tmp/after"
    cmp "$tmp/before" "$tmp/after"
done
head -1 "$tmp/status"
