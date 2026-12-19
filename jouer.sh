#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
mkdir -p .work/{tmp,cache} runs captures local
export TMPDIR="$PWD/.work/tmp" XDG_CACHE_HOME="$PWD/.work/cache"
if [[ -x bin/ikaros && "${IKAROS_REBUILD:-0}" != 1 ]]; then
    app=bin/ikaros
else
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel 4
    app=build/ikaros
fi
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
