#!/usr/bin/env bash
# Film du challenge 04. Les images et les sons viennent exclusivement du simulateur.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
root=$PWD
if [[ ${1:-} == --tour ]]; then shift; exec "$root/tour.sh" "$@"; fi
usage() { printf 'Usage  ./challenge.sh [--long] [--apercu] ou ./challenge.sh --tour [--apercu | --verifier | --controle]\n' >&2; exit 2; }
duration=26
prefix=
quality=(-crf 16)
chapter_input=()
chapter_map=()
title="IKAROS 0.7.0 • Perth • Astra 6.3 / Challenge 04"
if [[ ${1:-} == --long ]]; then
    shift
    duration=108
    prefix=long-
    quality=(-crf 18 -maxrate 19M -bufsize 30M)
    chapter_input=(-f ffmetadata -i "$root/tools/challenge-long.ffmeta")
    chapter_map=(-map_chapters 2)
    title="IKAROS 0.7.0 • Du Val d’Or à Perth • Astra 6.3 / Challenge 04"
fi
if (( $# > 1 )); then usage; fi
case "${1:---radeon}" in
  --radeon) mode=--radeon; format=1920x1080; fps=60; name=Radeon780M ;;
  --apercu) mode=--apercu; format=1280x720; fps=30; name=apercu ;;
  *) usage ;;
esac
mode="--${prefix}${mode#--}"
name="${prefix}$name"
for tool in ffmpeg ffprobe cmake ninja; do
    command -v "$tool" >/dev/null || { printf '%s est absent.\n' "$tool" >&2; exit 1; }
done
mkdir -p .work/{cache,tmp} captures
export XDG_CACHE_HOME="$root/.work/cache" TMPDIR="$root/.work/tmp" EGL_PLATFORM=surfaceless
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target ikaros_challenge
work=$(mktemp -d "$root/.work/film-XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
cd "$work"
ln -s "$root/assets" assets
mkdir local runs

# Pipe only the game framebuffer to the encoder. No screen or microphone input.
"$root/build/ikaros_challenge" "$mode" | ffmpeg -hide_banner -loglevel error -nostdin \
    -f rawvideo -pixel_format rgb24 -video_size "$format" -framerate "$fps" -i pipe:0 \
    -vf "vflip,scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 "${quality[@]}" \
    -preset veryfast -threads 4 -g "$((2*fps))" -an image.mp4

frames=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 image.mp4)
if [[ "$frames" != "$((duration*fps))" || "$(stat -c %s vent.f32)" != "$((duration*48000*2*4))" ]]; then
    printf 'Prise vidéo ou piste sonore incomplète.\n' >&2
    exit 1
fi
# Include the original geographic credits and their URLs in the MP4.
credits=$(sed -n '/^Perth • Synthetic Reality/,$p' assets/perth/NOTICE.txt)
ffmpeg -hide_banner -loglevel error -nostdin -i image.mp4 -f f32le -ar 48000 -ac 2 -i vent.f32 \
    "${chapter_input[@]}" -map 0:v:0 -map 1:a:0 "${chapter_map[@]}" -c:v copy \
    -bsf:v h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1 \
    -colorspace bt709 -color_trc bt709 -color_primaries bt709 -color_range tv \
    -c:a aac -b:a 192k -movflags +faststart+write_colr \
    -metadata title="$title" \
    -metadata comment="Vol simulé, commandes scriptées, rendu image par image. $credits" film.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,avg_frame_rate,nb_frames,duration \
    -of compact film.mp4 >> rendu.txt
grep -q 'codec_name=aac' rendu.txt
grep -q 'codec_name=h264' rendu.txt

# Link only finished files. Preserve any previous takes, including concurrent exports.
out="$root/captures/IKAROS-Astra63-04-$name"
if [[ -e "$out.mp4" || -e "$out.txt" ]]; then out="$out-${work##*-}"; fi
ln -- film.mp4 "$out.mp4"
ln -- rendu.txt "$out.txt"
cat rendu.txt
printf '\nFilm prêt dans %s.mp4\n' "$out"
