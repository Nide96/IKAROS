#!/usr/bin/env bash
# Usage: stage.sh <game executable> <new AppDir> <download directory>
set -euo pipefail
binary=$(realpath "$1")
build=$(dirname "$binary")
app=$(realpath -m "$2")
deps=$(realpath "$3")
cd -- "$(dirname -- "$0")/../.."
pkg=packaging/linux
id=io.github.Nide96.IKAROS
sys=${SYSROOT:-/}
prefix=${DEPS_PREFIX:-$sys/usr/local}
libs=$app/usr/lib/ikaros
share=$app/usr/share
game=$share/ikaros
notices=$game/licenses

cmake -P tools/maps.cmake
if [[ -e assets/parts/SHA256SUMS ]]; then (cd assets && sha256sum -c parts/SHA256SUMS); fi
mkdir "$app"
mkdir -p "$app/usr/bin" "$libs" "$game/assets" "$notices" "$share/applications" "$share/icons/hicolor/128x128/apps"
install -m755 "$pkg/ikaros" "$app/usr/bin/ikaros"
install -m755 "$pkg/AppRun" "$app/AppRun"
install -m644 "$pkg/$id.desktop" "$share/applications/"
rsvg-convert "$pkg/$id.svg" -o "$share/icons/hicolor/128x128/apps/$id.png"
ln -s "usr/share/applications/$id.desktop" "$app/$id.desktop"
ln -s "usr/share/icons/hicolor/128x128/apps/$id.png" "$app/$id.png"
ln -s "$id.png" "$app/.DirIcon"
install -m755 "$binary" "$libs/ikaros"
install -m755 "$build/ikaros_menu" "$libs/"
apps=("$libs/ikaros" "$libs/ikaros_menu")
if [[ -x "$build/ikaros_gpu" ]]; then
    install -m755 "$build/ikaros_gpu" "$libs/"
    apps+=("$libs/ikaros_gpu")
    mkdir "$libs/gpu"
    install -m644 "$build"/gpu/*.spv "$build"/gpu/*.ikb "$libs/gpu/"
    install -m644 "$build/gpu/paris.i7c" "$build/gpu/paris.iko" "$build/gpu/paris.ikl2" "$build/gpu/rivoli.ikm" "$libs/gpu/"
    # Match the checked-in volumes, excluding any stale outputs from an older build.
    for volume in assets/light/*.ikz; do
        install -m644 "$build/gpu/${volume##*/}" "$libs/gpu/"
    done
fi
install -m755 "$prefix/lib/libSDL3.so.0" "$libs/"
# The replay player opens its codecs via SDL_LoadObject. They do not appear in ldd.
for name in libepoxy.so.0 libfreetype.so.6 libpng16.so.16 libturbojpeg.so.0 libjson-c.so.5 \
            libbrotlidec.so.1 libbrotlicommon.so.1 libz.so.1 \
            libdav1d.so.6 libvorbisfile.so.3 libvorbis.so.0 libogg.so.0; do
    file="$sys/usr/lib/x86_64-linux-gnu/$name"
    if [[ ! -e "$file" ]]; then file="$sys/lib/x86_64-linux-gnu/$name"; fi
    install -m755 "$file" "$libs/"
done
# Only our executables use private libraries. SDL loads the host graphics stack.
for exe in "${apps[@]}"; do
    strip --strip-unneeded "$exe"
    patchelf --force-rpath --set-rpath '$ORIGIN' "$exe"
    if patchelf --print-needed "$exe" | grep -q '^libcurl'; then
        echo "Expected static libcurl in $exe" >&2
        exit 1
    fi
done
# SDL_GetBasePath points to usr/lib/ikaros in the native bundle.
install -d "$app/usr/lib/docs/rc-n3"
install -m644 docs/rc-n3/usb.py docs/rc-n3/70-ikaros-rc-n3.rules "$app/usr/lib/docs/rc-n3/"
install -m644 flight.cfg LICENSE CREDITS.md "$game/"
mkdir -p "$game/src" "$game/tools"
install -m644 src/{furniture_data,storefront_data}.inc "$game/src/"
for chapter in v{63..102}; do
    mkdir -p "$game/docs/$chapter"
    install -m644 "docs/$chapter/"*.md "$game/docs/$chapter/"
done
install -m644 docs/v63/{paris-est.csv,perimetre.json,toitures.csv,toitures.json} "$game/docs/v63/"
install -m644 docs/v73/points-ign.sha256 "$game/docs/v73/"
install -m644 docs/v76/profils.csv "$game/docs/v76/"
install -m644 docs/v82/{axes,contacts}{,-canal}.csv "$game/docs/v82/"
install -m644 tools/perth_freeways.csv tools/perth_walks.csv tools/paris-200.csv "$game/tools/"
for chapter in v114 v115; do
    install -Dm644 "docs/$chapter/carnet.jpg" "$game/docs/$chapter/carnet.jpg"
done
mkdir -p "$game/docs/v116"
install -m644 docs/v116/{film.ivf,film.ogg,ambiances.ogg,CREDITS.md} "$game/docs/v116/"
mkdir -p "$game/docs/media"
install -m644 docs/media/{paris-eiffel,perth-blue-hour,val-d-or,premier-iena,premier-tunnel,premier-sprint}.jpg "$game/docs/media/"
cp -R fonts "$game/"
cp -R assets/{IK04.mesh,paris,perth} "$game/assets/"
if [[ -d assets/previews ]]; then
    install -d "$game/assets/previews"
    install -m644 assets/previews/*.ikclip "$game/assets/previews/"
fi
find "$game/assets" -type f -name '*.sha256' -delete
for name in libepoxy0 libturbojpeg0 libfreetype6 libjson-c5 libbrotli1 zlib1g libpng16-16 libglm-dev \
            libdav1d6 libvorbisfile3 libvorbis0a libogg0; do
    install -m644 "$sys/usr/share/doc/$name/copyright" "$notices/$name.txt"
done
install -m644 "$deps/SDL3-3.4.22/LICENSE.txt" "$notices/SDL3.txt"
install -m644 "$deps/curl-8.24.0/COPYING" "$notices/curl.txt"
