#!/usr/bin/env bash
# Add this checkout to the user's application menu. Keep the Flatpak entry separate.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd -P)
data=${XDG_DATA_HOME:-}
if [[ $data != /* ]]; then data="$HOME/.local/share"; fi
apps="$data/applications"
entry="$apps/io.github.Nide96.IKAROS-source.desktop"
mode=644
if [[ ${1:-} == --local || ${1:-} == --remove-local ]]; then
    # This file contains absolute paths, so keep it out of source control.
    apps=$root
    entry="$root/IKAROS.desktop"
    mode=755
fi
marker='X-IKAROS-Source=true'
if [[ -L $entry || ( -e $entry && ! -f $entry ) ]] ||
   { [[ -f $entry ]] && ! grep -Fxq "$marker" "$entry"; }; then
    echo "Fichier existant non géré / Unmanaged file: $entry" >&2
    exit 1
fi
case "${1:-}" in
    --remove|--remove-local) rm -f -- "$entry"; exit 0 ;;
    ''|--local) ;;
    *) echo "Usage: $0 [--local|--remove|--remove-local]" >&2; exit 2 ;;
esac
[[ -x $root/jouer.sh && $root != *$'\n'* && $root != *$'\r'* ]] || exit 1
mkdir -p "$apps"
tmp=$(mktemp "$apps/.ikaros.XXXXXX")
trap 'rm -f -- "$tmp"' EXIT
# The desktop spec expands escapes twice in Exec and once in Icon.
program=$(printf '%s' "$root/jouer.sh" | sed 's/[\`"$\\]/\\&/g; s/\\/\\\\/g; s/%/%%/g')
icon=$(printf '%s' "$root/packaging/linux/io.github.Nide96.IKAROS.svg" | sed 's/\\/\\\\/g')
cat > "$tmp" <<ENTRY
[Desktop Entry]
Type=Application
Name=IKAROS
Comment=Choose a renderer and prepare your FPV flight
Comment[fr]=Choisir le moteur graphique et préparer le vol FPV
Icon=$icon
Exec="$program"
Terminal=false
Categories=Game;Simulation;
Keywords=FPV;Drone;Flight;Vulkan;OpenGL;
$marker
ENTRY
chmod "$mode" "$tmp"
mv -f -- "$tmp" "$entry"
printf '%s\n' "$entry"
