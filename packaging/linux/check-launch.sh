#!/usr/bin/env bash
# Test the public wrappers against inert executables, without a display or GPU.
set -euo pipefail
cd "$(dirname -- "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
tmp=$(realpath "$work")
export XDG_DATA_HOME="$tmp/test data" IKAROS_REBUILD=0
unset IKAROS_DISABLE_VULKAN IKAROS_RC_NX IKAROS_RC_N3
r="$tmp/source 100% été"
app="$tmp/AppDir/usr"
mkdir -p "$r/bin" "$r/packaging/linux" "$app/bin" "$app/lib/ikaros" "$app/share/ikaros"
cp jouer.sh "$r/"
cp packaging/linux/{raccourci.sh,*.svg} "$r/packaging/linux/"
cp packaging/linux/ikaros "$app/bin/"
cp flight.cfg "$app/share/ikaros/"
for target in ikaros ikaros_menu ikaros_gpu; do
    cat > "$r/bin/$target" <<'STUB'
#!/usr/bin/env bash
printf '%s' "${0##*/}"
if [[ -n ${IKAROS_RC_NX:-} ]]; then printf '<radio:%s>' "$IKAROS_RC_NX"; fi
if [[ ${IKAROS_DISABLE_VULKAN:-0} == 1 ]]; then printf '<no-vulkan>'; fi
for arg in "$@"; do printf '<%s>' "$arg"; done
STUB
    chmod +x "$r/bin/$target"
    cp "$r/bin/$target" "$app/lib/ikaros"
done
check_launch() {
    local want=$1 got
    shift
    got=$("$start" "$@")
    if [[ $want != "$got" ]]; then
        echo "Bad routing: $start $* => $got, expected $want" >&2
        exit 1
    fi
}
for start in "$r/jouer.sh" "$app/bin/ikaros"; do
    check_launch ikaros_menu
    check_launch ikaros_menu --menu
    for model in n1 n2 n3; do
        check_launch "ikaros_menu<radio:$model>" "--rc-$model"
    done
    check_launch 'ikaros_menu<radio:auto><--deck>' --dji --deck
    check_launch ikaros_menu
    check_launch 'ikaros_menu<--deck>' --deck
    check_launch 'ikaros_menu<--deck>' --menu --deck
    check_launch 'ikaros_menu<--deck>' --deck --menu
    for preset in --passeport --paris-mystere --heure-bleue --ma-rue --saint-lazare --derniere-rame --last-train --navigation --verrieres --ventre --sentier --tuileries --cathedrale; do
        check_launch "ikaros_menu<$preset>" "$preset"
        check_launch "ikaros_menu<--deck><$preset>" --deck "$preset"
        check_launch "ikaros_menu<--deck><$preset>" --deck --menu "$preset"
    done
    check_launch ikaros --opengl
    check_launch 'ikaros<--paris><2><100><12>' --opengl --paris 2 100 12
    check_launch 'ikaros<--deck><--check-maps>' --deck --check-maps
    check_launch 'ikaros<--smoke>' --smoke
    check_launch 'ikaros_gpu<--paris><12><--medium>' --sdl-gpu --paris 12 --medium
    check_launch 'ikaros_gpu<--paris><21><--medium>' --sdl-gpu --paris 21 --medium
    check_launch 'ikaros_gpu<--paris><12><--medium>' --vulkan --paris 12 --medium
    check_launch 'ikaros_gpu<--visite-monuments>' --vulkan --visite-monuments
    check_launch 'ikaros<--benchmark-rivoli><2><100><1>' --benchmark-rivoli 2 100 1
done
# Simulate a source rebuild with stale executables. Only the interactive
# launcher may recover from a failed Vulkan build.
(
    start="$r/jouer.sh"
    mkdir "$tmp/tools"
    cp -R "$r/bin" "$r/build"
    export PATH="$tmp/tools:$PATH" IKAROS_REBUILD=1
    ln -s /bin/true "$tmp/tools/pkg-config"
    ln -s /bin/true "$tmp/tools/glslc"
    cat > "$tmp/tools/cmake" <<'STUB'
#!/usr/bin/env bash
[[ $1 == -S ]] && exit 0
case "${!#}" in
    ikaros_launch|ikaros_gpu) [[ $fail == none ]] ;;
    ikaros_menu|ikaros) [[ $fail != all ]] ;;
    *) exit 2 ;;
esac
STUB
    chmod +x "$tmp/tools/cmake"
    export fail=none
    check_launch ikaros_menu
    fail=vulkan
    check_launch 'ikaros_menu<no-vulkan><--deck>' --menu --deck 2>"$tmp/fallback"
    grep -q OpenGL "$tmp/fallback"
    check_launch 'ikaros<--help>' --opengl --help
    if "$start" --vulkan --benchmark-paris >/dev/null; then exit 1; fi
    fail=all
    if "$start" >/dev/null; then exit 1; fi
)
cmp flight.cfg "$XDG_DATA_HOME/ikaros/flight.cfg"
entry=$("$r/packaging/linux/raccourci.sh")
if command -v desktop-file-validate >/dev/null; then desktop-file-validate "$entry"; fi
grep -Fq 'source 100%% été/jouer.sh"' "$entry"
"$r/packaging/linux/raccourci.sh" >/dev/null
"$r/packaging/linux/raccourci.sh" --remove
[[ ! -e $entry ]]
local_entry=$("$r/packaging/linux/raccourci.sh" --local)
[[ "$local_entry" == "$r/IKAROS.desktop" && -x "$local_entry" ]]
if command -v desktop-file-validate >/dev/null; then desktop-file-validate "$local_entry"; fi
"$r/packaging/linux/raccourci.sh" --remove-local
[[ ! -e "$local_entry" ]]
echo Other > "$entry"
if "$r/packaging/linux/raccourci.sh" --remove 2>/dev/null; then exit 1; fi
[[ -f $entry && $(cat "$entry") == Other ]]
echo "Source + AppImage/Flatpak dispatch, desktop entry OK"
