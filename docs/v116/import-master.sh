#!/usr/bin/env bash
# Prepare the new cut separately. No dependency on FFmpeg at game startup.
set -euo pipefail
if (( $# != 2 )); then
    echo "Usage: $0 IKAROS_The_First_Flight_Master.mov new-directory" >&2
    exit 2
fi
input=$1
out=$2
hash=77d19c56530037edaaa2790a03d3d3602992f2be470e55ec9a11f8bfdf125367
if [[ $(sha256sum < "$input") != "$hash  -" ]]; then
    echo "Unexpected master. Check cut, frame rate and duration before changing the reference." >&2
    exit 1
fi
mkdir -- "$out"
ffmpeg -nostdin -hide_banner -loglevel warning -xerror -threads 5 -i "$input" \
    -map 0:v:0 -an -filter_threads 4 \
    -vf "settb=1/30,setpts=N,scale=1280:720:flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt709,setsar=1" \
    -r 30 -fps_mode cfr -pix_fmt yuv420p -colorspace bt709 -color_trc bt709 -color_primaries bt709 -color_range tv \
    -c:v libsvtav1 -preset 7 -svtav1-params "lp=6:film-grain=0:fast-decode=1" -crf 25 -g 90 -f ivf "$out/film.ivf" \
    -map 0:a:0 -vn -af 'aresample=32000,atrim=end_sample=2496000,afade=t=out:st=77.97:d=0.03' \
    -ar 32000 -ac 2 -c:a libvorbis -q:a 6 "$out/film.ogg"
probe() {
    ffprobe -v error -show_entries "stream=$2" -of default=noprint_wrappers=1:nokey=1 "$1"
}
[[ $(probe "$out/film.ivf" width,height,r_frame_rate,duration_ts) == $'1280\n720\n30/1\n2340' ]]
[[ $(probe "$out/film.ogg" sample_rate,channels,duration_ts) == $'32000\n2\n2496000' ]]
ffmpeg -nostdin -v error -xerror -threads 3 -i "$out/film.ivf" -i "$out/film.ogg" -map 0:v -map 1:a -f null -
echo "Ready: $out/film.ivf + $out/film.ogg"
