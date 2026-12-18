#!/usr/bin/env bash
# IKAROS • Le tour des trois cartes. Aucune capture du bureau ni du microphone.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
root=$PWD
usage() { printf 'Usage  ./tour.sh [--radeon | --apercu | --verifier | --controle]\n' >&2; exit 2; }
(( $# <= 1 )) || usage
mode=${1:---radeon}
case "$mode" in
    --radeon)   format=1920x1080; fps=60; name=Radeon780M ;;
    --apercu)   format=1280x720; fps=30; name=apercu ;;
    --controle) format=480x270; fps=2; name=controle-2fps ;;
    --verifier) ;;
    *) usage ;;
esac
tools=(cmake ninja)
if [[ $mode != --verifier ]]; then tools+=(ffmpeg ffprobe python3); fi
for tool in "${tools[@]}"; do
    command -v "$tool" >/dev/null || { echo "Outil absent • $tool" >&2; exit 1; }
done
mkdir -p .work/{cache,tmp}
export XDG_CACHE_HOME="$root/.work/cache" TMPDIR="$root/.work/tmp" EGL_PLATFORM=surfaceless
if [[ $mode != --verifier ]]; then
    python3 -c 'import numpy, scipy.signal, scipy.interpolate, scipy.io.wavfile' || {
        echo 'NumPy et SciPy sont nécessaires à la musique. Sous CachyOS, installer python-numpy et python-scipy.' >&2
        exit 1
    }
fi
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target ikaros_tour
if [[ $mode == --verifier ]]; then exec ./build/ikaros_tour "$mode"; fi

mkdir -p captures
work=$(mktemp -d "$root/.work/tour-XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
cd "$work"
ln -s "$root/assets" assets

# The renderer refuses the Radeon preset on other GPUs, including llvmpipe.
"$root/build/ikaros_tour" "$mode" | ffmpeg -hide_banner -loglevel error -nostdin \
    -f rawvideo -pixel_format rgb24 -video_size "$format" -framerate "$fps" -i pipe:0 \
    -vf "vflip,scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 -crf 17 \
    -preset veryfast -threads 4 -g "$((2*fps))" -an image.mp4

duration=120
frames=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 image.mp4)
if [[ $frames != "$((duration*fps))" || $(stat -c %s vent.f32) != "$((duration*48000*2*4))" ]]; then
    echo 'La prise de vue ou les bruitages sont incomplets.' >&2
    exit 1
fi
echo 'Rendu de Grieg, puis mixage avec les rotors, le vent, les impacts et les immersions.'
python3 "$root/tools/grieg.py" grieg.wav
if [[ $(ffprobe -v error -select_streams a:0 -show_entries stream=duration_ts -of csv=p=0 grieg.wav) != "$((duration*48000))" ]]; then
    echo 'Durée musicale incorrecte.' >&2
    exit 1
fi
cat > credits.txt <<'CREDITS'
IKAROS • Nide96 • Vols simulés, pilotage scripté à 480 Hz, rendu image par image.
Edvard Grieg • Dans l’antre du roi de la montagne, Peer Gynt, suite n° 1, op. 46, IV.
Adaptation instrumentale pour IKAROS de la réduction pour piano, Peters 9563, vers 1910, p. 16 à 20.
https://imslp.org/wiki/Peer_Gynt_Suite_No.1,_Op.46_(Grieg,_Edvard)#IMSLP66080
Paris • Données adaptées le 18 décembre 2026. © IGN, © Ville de Paris et © Immergis pour la Ville de Paris (Licence Ouverte 2.0).
Perth • Adaptation de Perth Synthetic Reality https://github.com/elcronos/perth-synthetic-reality/releases/tag/v1.0.0
Monuments et ponts adaptés, © 2026 Codriver / 9570-6198 Québec inc. https://3d-assets.codriver.io/ (CC BY 4.0).
© OpenStreetMap contributors (ODbL 1.0) https://www.openstreetmap.org/copyright
Données adaptées et attributions complètes https://github.com/Nide96/IKAROS/blob/main/CREDITS.md
CREDITS
sed -n '/^Perth • Synthetic Reality/,$p' assets/perth/NOTICE.txt >> credits.txt

ffmpeg -hide_banner -loglevel error -nostdin -i image.mp4 -f f32le -ar 48000 -ac 2 -i vent.f32 \
    -i grieg.wav -f ffmetadata -i chapitres.ffmeta \
    -filter_complex '[2:a]volume=0.63[music];[1:a][music]amix=inputs=2:duration=first:normalize=0,alimiter=limit=0.89:level=0:latency=1[mix]' \
    -map 0:v:0 -map '[mix]' -map_chapters 3 -c:v copy -c:a aac -b:a 256k -ar 48000 \
    -movflags +faststart+write_colr -metadata title="IKAROS • Val d’Or, Perth et Paris" \
    -metadata artist="Nide96" -metadata comment="$(cat credits.txt)" film.mp4
ffprobe -v error -show_streams -show_chapters -of json film.mp4 > controle.json
python3 - "$fps" "$format" "$duration" <<'PY'
import json
import sys
from fractions import Fraction
from pathlib import Path

fps, size, seconds = int(sys.argv[1]), sys.argv[2], int(sys.argv[3])
report = json.loads(Path("controle.json").read_text())
video, audio = report["streams"][:2]
chapters = report["chapters"]
if not (
    video["codec_name"] == "h264" and video["pix_fmt"] == "yuv420p"
    and f"{video['width']}x{video['height']}" == size
    and int(video["nb_frames"]) == fps * seconds and Fraction(video["avg_frame_rate"]) == fps
    and audio["codec_name"] == "aac" and audio["channels"] == 2 and int(audio["sample_rate"]) == 48000
    and all(abs(float(stream["duration"]) - seconds) < 0.001 for stream in (video, audio))
    and len(chapters) == 18 and float(chapters[0]["start_time"]) == 0
    and float(chapters[-1]["end_time"]) == seconds
    and all(a["end_time"] == b["start_time"] for a, b in zip(chapters, chapters[1:]))
):
    raise SystemExit("Vérification du MP4 échouée")
PY
cat credits.txt >> rendu.txt
out="$root/captures/IKAROS-Tour-$name"
if [[ -e "$out.mp4" || -e "$out.txt" ]]; then out="$out-${work##*-}"; fi
ln -- film.mp4 "$out.mp4"
ln -- rendu.txt "$out.txt"
printf '\nFilm prêt • %s.mp4\nRapport et crédits • %s.txt\n' "$out" "$out"
