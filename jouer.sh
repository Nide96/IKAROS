#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
mkdir -p .work/{tmp,cache} runs captures local
export TMPDIR="$PWD/.work/tmp" XDG_CACHE_HOME="$PWD/.work/cache"
# Keep the direct flight, gallery and benchmark arguments non-interactive.
target=ikaros
case "${1:-}" in
    '') target=ikaros_menu ;;
    --menu) target=ikaros_menu; shift ;;
    --deck)
        if [[ $# == 1 || "${2:-}" == --menu ]]; then
            target=ikaros_menu
            set -- --deck "${@:3}"
        fi ;;
    --opengl) shift ;;
    --sdl-gpu|--vulkan) target=ikaros_gpu; shift ;;
esac
if [[ -x bin/$target && "${IKAROS_REBUILD:-0}" != 1 ]]; then
    app=bin/$target
else
    if [[ $target == ikaros_gpu ]] && {
        ! pkg-config --atleast-version=3.4.0 sdl3 || ! command -v glslc >/dev/null
    }; then
        echo "SDL GPU / Vulkan requiert SDL 3.4 et glslc (shaderc)." >&2
        exit 1
    fi
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    if [[ $target == ikaros_menu && ${IKAROS_DISABLE_VULKAN:-0} != 1 ]]; then
        if ! cmake --build build --parallel 4 --target ikaros_launch; then
            cmake --build build --parallel 4 --target ikaros_menu
            # A previous build may have left an executable and stale shaders.
            export IKAROS_DISABLE_VULKAN=1
            echo "IKAROS • Échec de la compilation Vulkan, lancement avec OpenGL." >&2
        fi
    else
        cmake --build build --parallel 4 --target "$target"
    fi
    app=build/$target
fi
if [[ $target != ikaros ]]; then exec "$app" "$@"; fi
mode=${1:-}
if [[ "$mode" == --deck ]]; then mode=${2:-}; fi
case "$mode" in
  --smoke) export SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true ;;
  --check-maps|--gallery|--paris-gallery|--facades-gallery|--perth-gallery|--light-gallery|--film) export EGL_PLATFORM=surfaceless ;;
esac
if [[ "$mode" == "--film" ]]; then
    "$app" --film
    ffmpeg -hide_banner -loglevel error -y -i .work/video.mp4 -f f32le -ar 48000 -ac 2 -i .work/flight.f32 \
      -map 0:v -map 1:a -c:v copy -c:a aac -b:a 192k -movflags +faststart captures/IKAROS-Premier-vol.mp4
    exit
fi
exec "$app" "$@"
