#!/usr/bin/env bash
# Build inside Debian 12. All third-party installs stay under the build tree.
set -euo pipefail
cd "$(dirname "$0")/../.."
root=$PWD
packaging/linux/check-launch.sh
work=$(realpath -m "${1:-build/linux}")
jobs=${JOBS:-3}
mkdir -p "$work/deps" "$work/prefix"
cd "$work/deps"
fetch() {
    # A shared CI runner can hit the anonymous GitHub API quota. If the
    # asset API is unavailable, try its public download URL. In both cases
    # verify the pinned digest before using the executable.
    if ! curl -fsSL --retry 4 -H 'Accept: application/octet-stream' "$2" -o "$1"; then
        [[ -n ${4:-} ]] || return 1
        curl -fsSL --retry 4 "$4" -o "$1"
    fi
    printf '%s  %s\n' "$3" "$1" | sha256sum --check
}
fetch SDL.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz \
    60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
fetch curl.tar.gz https://github.com/curl/curl/releases/download/curl-8_24_0/curl-8.24.0.tar.gz \
    879678355aba249bff88332d297dae28c606dbd435720faa52d166c2abf15ef4
fetch appimagetool https://api.github.com/repos/AppImage/appimagetool/releases/assets/715388534 \
    e8c1169c4af66c3184d7ee110713d4be04befe671fa358e2c1591ee840553b03 \
    https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
fetch runtime-x86_64 https://api.github.com/repos/AppImage/type2-runtime/releases/assets/657374641 \
    617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46 \
    https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64
chmod +x appimagetool runtime-x86_64
tar xzf SDL.tar.gz
tar xzf curl.tar.gz
export DEPS_PREFIX="$work/prefix"
build_dep() {
    local src=$1
    shift
    cmake -S "$src" -B "$work/$src" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$DEPS_PREFIX" -DCMAKE_INSTALL_LIBDIR=lib "$@"
    cmake --build "$work/$src" --parallel "$jobs"
    cmake --install "$work/$src"
}
build_dep SDL3-3.4.22 -DSDL_INSTALL=ON -DSDL_INSTALL_CPACK=OFF -DSDL_STATIC=OFF -DSDL_SHARED=ON \
    -DSDL_DEPS_SHARED=ON -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF -DSDL_WAYLAND=ON \
    -DSDL_X11=ON -DSDL_X11_XTEST=OFF -DSDL_X11_XSCRNSAVER=ON -DSDL_X11_XSYNC=OFF -DSDL_VULKAN=ON \
    -DSDL_GPU=ON -DSDL_OPENGL=ON -DSDL_KMSDRM=OFF -DSDL_HIDAPI=ON -DSDL_LIBUDEV=ON \
    -DSDL_OFFSCREEN=ON -DSDL_OPENGLES=OFF
# curl 8.24 uses per-protocol switches. The instructor only needs HTTP on 127.0.0.1.
build_dep curl-8.24.0 -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DBUILD_CURL_EXE=OFF \
    -DBUILD_EXAMPLES=OFF -DBUILD_TESTING=OFF -DENABLE_CURL_MANUAL=OFF \
    -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF -DCURL_ENABLE_SSL=OFF -DCURL_USE_OPENSSL=OFF \
    -DCURL_USE_LIBPSL=OFF -DCURL_ZLIB=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_NGHTTP2=OFF \
    -DUSE_LIBIDN2=OFF -DCURL_DISABLE_LDAP=ON -DCURL_DISABLE_LDAPS=ON -DCURL_DISABLE_RTSP=ON \
    -DCURL_DISABLE_DICT=ON -DCURL_DISABLE_FILE=ON -DCURL_DISABLE_FTP=ON -DCURL_DISABLE_GOPHER=ON \
    -DCURL_DISABLE_IMAP=ON -DCURL_DISABLE_IPFS=ON -DCURL_DISABLE_MQTT=ON -DCURL_DISABLE_POP3=ON \
    -DCURL_DISABLE_SMTP=ON -DCURL_DISABLE_TELNET=ON -DCURL_DISABLE_TFTP=ON -DCURL_DISABLE_WEBSOCKETS=ON \
    -DCURL_USE_LIBSSH2=OFF -DCURL_USE_GSSAPI=OFF
export PKG_CONFIG_PATH="$DEPS_PREFIX/lib/pkgconfig"
cd "$root"
pkg-config --print-errors --exists dav1d vorbisfile
cmake -S . -B "$work/game" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/game" --parallel "$jobs" --target all ikaros_menu
python3 -B docs/rc-n3/usb_test.py
ctest --test-dir "$work/game" --output-on-failure -j2
sha256sum --check packaging/linux/SHA256SUMS
packaging/linux/stage.sh "$work/game/ikaros" "$work/AppDir" "$work/deps"
# Exercise the same F7/L1 replay path as the launcher in an empty profile.
# Resolve codecs via the staged libs and reject a silent host fallback.
libs="$work/AppDir/usr/lib/ikaros"
cmp "$work/game/gpu/paris.ikl2" "$libs/gpu/paris.ikl2"
for helper in usb.py 70-ikaros-rc-n3.rules; do
    cmp "docs/rc-n3/$helper" "$libs/../docs/rc-n3/$helper"
done
for codec in libdav1d.so.6 libvorbisfile.so.3; do
    LC_ALL=C grep -aFq "$codec" "$libs/ikaros_menu"
done
c++ -std=c++20 -Isrc docs/v116/check.cpp -o "$work/check-media" \
    $(pkg-config --cflags --libs sdl3 epoxy egl freetype2 libpng libturbojpeg) "$work/game/librcn3.a" -pthread -lz
patchelf --force-rpath --set-rpath "$libs" "$work/check-media"
(
    mkdir -p "$work/media-test/local"
    cd "$work/media-test"
    export IKAROS_RESOURCES="$work/AppDir/usr/share/ikaros" IKAROS_PROLOGUE_TRACE=1
    export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
    LD_DEBUG=libs "$work/check-media" 2>media.log || { tail -100 media.log; exit 1; }
    grep -Fq 'FirstFlight media film.ivf 1280x720 30fps mix' media.log
    for codec in libdav1d.so.6 libvorbisfile.so.3 libvorbis.so.0 libogg.so.0; do
        grep -Fq "calling init: $libs/$codec" media.log || { echo "Missing staged $codec" >&2; exit 1; }
    done
)
packaging/linux/package.sh "$work/AppDir" "$work/deps" dist appimage
