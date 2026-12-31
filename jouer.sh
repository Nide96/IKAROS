#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
# Opt in to the serial bridge for this invocation only. Pass all other
# options through the normal menu, Deck and renderer routing below.
case "${1:-}" in
    --rc-n1|--rc-n2|--rc-n3) export IKAROS_RC_NX="${1#--rc-}"; shift ;;
    --dji) export IKAROS_RC_NX=auto; shift ;;
esac
# Route the same menu shortcuts with or without the Deck prefix.
preset=${1:-}
if [ "$preset" = --deck ]; then preset=${2:-}; fi
case "$preset" in
    --passeport|--paris-mystere|--heure-bleue|--ma-rue|--saint-lazare|--derniere-rame|--last-train|--navigation|--verrieres|--ventre|--sentier|--tuileries|--cathedrale)
        set -- --menu "$@" ;;
esac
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
# Only an interactive menu launch owns this pipe. The reader draws the
# pre-launch window and drains to EOF even if SDL fails or the user hides it.
# Keep standard input available to the menu, with no shared status files.
prepare=0
meter=
if [[ $target == ikaros_menu && ${IKAROS_NO_SPLASH:-0} != 1 && -d /proc/self/fd ]] &&
   { (( $# == 0 )) || [[ $# == 1 && $1 == --deck ]]; }; then
    prepare=1
fi
start_preparation() {
    if (( prepare )) && [[ -x $1/ikaros_prepare ]]; then
        exec {meter}> >("$1/ikaros_prepare" || cat >/dev/null)
    fi
}
preparation_stage() {
    if [[ -n $meter ]]; then printf '%s\n' "$1" >&"$meter"; fi
}
build_target() {
    if [[ -z $meter ]]; then
        cmake --build build --parallel 4 --target "$1"
        return
    fi
    # Ninja supplies actual finished/total work. A no-op build emits no
    # counter. Preserve its diagnostics and pipefail exit status for Auto.
    NINJA_STATUS='[%f/%t] ' cmake --build build --parallel 4 --target "$1" |
        while IFS= read -r line || [[ -n $line ]]; do
            printf '%s\n' "$line"
            if [[ $line =~ ^\[([0-9]+)/([0-9]+)\] ]]; then
                preparation_stage "${BASH_REMATCH[1]}/${BASH_REMATCH[2]}"
                case "$line" in
                    *.spv) preparation_stage shaders ;;
                    *.ikb|*.ikz|*.iko|*.i7c|*.ikm) preparation_stage assets ;;
                    *.cpp.o|*"Linking CXX"*) preparation_stage simulator ;;
                esac
            fi
        done
}
configured_for_play() {
    # Ninja tracks CMake, map revisions and the shared GLSL headers. A full
    # configure still assembles split maps and discovers a new Vulkan SDK.
    local cache=build/CMakeCache.txt glslc
    [[ ${IKAROS_REBUILD:-0} != 1 && -r $cache && -s build/build.ninja &&
       ! -e assets/parts/SHA256SUMS && -x build/ikaros_menu && -x build/ikaros_prepare ]] &&
        grep -Fxq "CMAKE_HOME_DIRECTORY:INTERNAL=$(pwd -P)" "$cache" &&
        grep -Fxq 'CMAKE_GENERATOR:INTERNAL=Ninja' "$cache" &&
        grep -Fxq 'CMAKE_BUILD_TYPE:STRING=Release' "$cache" || return 1
    if [[ -d build/gpu ]]; then
        glslc=$(command -v glslc) &&
            grep -Fxq "IKAROS_GLSLC:FILEPATH=$glslc" "$cache" &&
            [[ -s build/gpu/generated.glsl && -s build/gpu/water.glsl &&
               -s build/gpu/airlight.glsl && -s build/gpu/vegetation.glsl ]]
    else
        ! command -v glslc >/dev/null
    fi
}
if [[ -x bin/$target && "${IKAROS_REBUILD:-0}" != 1 ]]; then
    start_preparation bin
    app=bin/$target
else
    if [[ $target == ikaros_gpu ]] && {
        ! pkg-config --atleast-version=3.4.0 sdl3 || ! command -v glslc >/dev/null
    }; then
        echo "SDL GPU / Vulkan requiert SDL 3.4 et glslc (shaderc)." >&2
        exit 1
    fi
    start_preparation build
    if ! configured_for_play; then
        cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    fi
    if (( prepare )) && [[ -f src/menu/prepare.cpp ]] &&
       [[ -z $meter || src/menu/prepare.cpp -nt build/ikaros_prepare ||
          src/menu/prepare.hpp -nt build/ikaros_prepare ||
          src/menu/prepare_view.hpp -nt build/ikaros_prepare ||
          src/menu/prologue.hpp -nt build/ikaros_prepare ||
          src/menu/cinema_choice.hpp -nt build/ikaros_prepare ||
          src/menu/canvas.hpp -nt build/ikaros_prepare ]]; then
        # A fresh checkout has no binary to display until this small
        # target is built. Failure must not stop a working launcher.
        if cmake --build build --parallel 2 --target ikaros_prepare && [[ -z $meter ]]; then
            start_preparation build
        fi
    fi
    preparation_stage build
    if [[ $target == ikaros_menu && ${IKAROS_DISABLE_VULKAN:-0} != 1 ]]; then
        if ! build_target ikaros_launch; then
            preparation_stage retry
            build_target ikaros_menu
            # A previous build may have left an executable and stale shaders.
            export IKAROS_DISABLE_VULKAN=1
            echo "IKAROS • Échec de la compilation Vulkan, lancement avec OpenGL." >&2
        fi
    else
        build_target "$target"
    fi
    app=build/$target
fi
if [[ -n $meter ]]; then
    preparation_stage menu
    export IKAROS_PREPARATION_PIPE="$$:$meter"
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
