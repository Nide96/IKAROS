#!/usr/bin/env bash
# Export the live stereo mixer without a sound card, microphone or graphics context.
set -euo pipefail
cd "$(dirname "$0")/.."
dest="${1:-captures/son}"
mkdir -p "$dest"
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target ikaros_audio
for part in mix piano effects selection; do
    case "$part" in
        mix) title="IKAROS · Des Alpes à la Seine"
             file=IKAROS-Vol.mp3 ;;
        selection) title="IKAROS · Survol et FPV"
                   file=IKAROS-Selection.mp3 ;;
        piano) title="Prélude en do majeur · BWV 846/1 · Mesures 1 à 19"
               file=IKAROS-Prelude.mp3 ;;
        effects) title="IKAROS · Ambiances et bruitages"
                 file=IKAROS-Bruitages.mp3 ;;
    esac
    credits=(-metadata "artist=IKAROS / Nide96" -metadata "album=IKAROS · The First Flight"
             -metadata "title=$title")
    if [[ "$part" == selection ]]; then
        credits+=(-metadata "composer=Mendelssohn, Debussy, Chopin, Brahms, Vivaldi, Beethoven, Chopin, Bach"
                  -metadata "comment=Op. 30/6, Clair de lune, Op. 28/4, Op. 118/2, RV 356/I, Op. 2/1/IV, Op. 10/12, BWV 847/1. Electronic adaptations of public-domain scores (Mutopia), see CREDITS.md.")
    elif [[ "$part" == mix ]]; then
        credits+=(-metadata "composer=Felix Mendelssohn, Antonio Vivaldi, Claude Debussy"
                  -metadata "comment=Op. 30/6, RV 356/I, Clair de lune. Electronic adaptations of public-domain scores (Mutopia), see CREDITS.md. Procedural flight effects.")
    elif [[ "$part" == piano ]]; then
        credits+=(-metadata "composer=Johann Sebastian Bach"
                  -metadata "comment=BWV 846/1, bars 1-19. Bach-Gesellschaft XIV, Kroll, 1866. Synthetic electric piano adaptation for IKAROS. No third-party recordings.")
    else
        credits+=(-metadata "comment=Procedural flight effects and soundscapes. No music or recordings.")
    fi
    ./build/ikaros_audio "$part" "$work/stereo.f32"
    ffmpeg -y -nostdin -loglevel error -f f32le -ar 48000 -ac 2 -i "$work/stereo.f32" \
        -codec:a libmp3lame -b:a 224k "${credits[@]}" "$work/$file"
    mv -f "$work/$file" "$dest/$file"
    printf '%s\n' "$dest/$file"
done
