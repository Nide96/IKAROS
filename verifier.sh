#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
mkdir -p .work/{tmp,cache,qa}
export TMPDIR="$PWD/.work/tmp" XDG_CACHE_HOME="$PWD/.work/cache"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all paris_visual
ctest --test-dir build --output-on-failure
python3 -B -m unittest discover -s tests -p test_codex_780m.py
root=$PWD
cd .work/qa
ln -sfn "$root/assets" assets
export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true
"$root/build/paris_visual" roadmask 640 2
IKAROS_TAA=1 "$root/build/paris_visual" temporal 640 2
SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy "$root/build/ikaros" --smoke
"$root/build/ikaros" --gallery 960
"$root/build/ikaros" --perth-gallery 960
"$root/build/ikaros" --paris-gallery 960
"$root/build/ikaros" --facades-gallery 960
python3 -B - <<'PY'
import csv,json,math,pathlib
test=next((x for x in sorted(pathlib.Path("runs").glob("*.json"),reverse=True)
           if json.loads(x.read_text())["result"]=="landed"),None)
assert test is not None
d=json.loads(test.read_text())
assert d["assisted"] and d["gates"]==3 and d["landing_mps"]<1.65
samples=list(csv.DictReader(test.with_suffix(".csv").open()))
assert len(samples)>500 and all(math.isfinite(float(v)) for row in samples for k,v in row.items() if k!="mode")
assert all(float(b["t_s"])>float(a["t_s"]) for a,b in zip(samples,samples[1:]))
print("Journal de vol cohérent,",len(samples),"échantillons.")
PY
