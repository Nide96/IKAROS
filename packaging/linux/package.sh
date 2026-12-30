#!/usr/bin/env bash
# Usage: package.sh <AppDir> <download directory> <output> [appimage|flatpak|both]
set -euo pipefail
app=$(realpath "$1")
deps=$(realpath "$2")
mkdir -p "$3"
out=$(realpath "$3")
format=${4:-both}
id=io.github.Nide96.IKAROS
VERSION=$(cat "$(dirname "$0")/VERSION")
stem="IKAROS-$VERSION-x86_64"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
if [[ $format == appimage || $format == both ]]; then
    (cd "$deps" && sha256sum --check <<'HASHES'
e8c1169c4af66c3184d7ee110713d4be04befe671fa358e2c1591ee840553b03  appimagetool
617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46  runtime-x86_64
HASHES
    )
    "$deps/appimagetool" --appimage-extract >/dev/null
    ARCH=x86_64 VERSION="$VERSION" squashfs-root/AppRun -n --runtime-file "$deps/runtime-x86_64" \
        "$app" "$out/$stem.AppImage"
fi
if [[ $format == flatpak || $format == both ]]; then
    # Match the release workflow's X.Y.Z-rc.N syntax for both Flatpak steps.
    number='(0|[1-9][0-9]*)'
    branch=stable
    if [[ $VERSION =~ ^$number[.]$number[.]$number-rc[.]$number$ ]]; then
        branch=rc
    fi
    mkdir game
    cp -a "$app/usr" game/files
    cat >game/metadata <<METADATA
[Application]
name=$id
runtime=org.freedesktop.Platform/x86_64/25.08
sdk=org.freedesktop.Sdk/x86_64/25.08
METADATA
    flatpak build-finish --command=ikaros --share=ipc --socket=wayland --socket=fallback-x11 \
        --socket=pulseaudio --device=dri --device=input game
    flatpak build-export --arch=x86_64 repo game "$branch"
    flatpak build-bundle --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo \
        repo "$out/$stem.flatpak" "$id" "$branch"
fi
if [[ $format == both ]]; then
    (cd "$out" && sha256sum "$stem.AppImage" "$stem.flatpak" > SHA256SUMS)
elif [[ $format != flatpak && $format != appimage ]]; then
    echo "Expected appimage, flatpak or both" >&2
    exit 2
fi
