#!/usr/bin/env bash
# The real window and real menu in SDL's dummy driver. The compilation
# transcript below is synthetic, including the two failure paths.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
source_root=$(cd -- "$(dirname -- "$0")/.." && pwd)
export PATH="$tmp:$PATH" IKAROS_RESOURCES="$source_root"
export CARD="$1" MENU="$2"
unset IKAROS_NO_SPLASH IKAROS_DISABLE_VULKAN IKAROS_REBUILD
mkdir -p "$tmp/été 10%/build"
cd "$tmp/été 10%"
cp "$source_root/jouer.sh" .
cat > "$tmp/cmake" <<'STUB'
#!/usr/bin/env bash
if [[ $1 == -S ]]; then exit 0; fi
echo "[1/8] Generating assets"
echo "[2/8] Building"
case ${!#} in
    ikaros_launch) [[ $case_id == ok ]] || exit 1 ;;
    ikaros_menu) [[ $case_id != fail ]] || exit 1 ;;
    *) exit 2 ;;
esac
echo "[8/8] Linking"
STUB
cat > build/ikaros_prepare <<'STUB'
#!/usr/bin/env bash
set -eo pipefail
if [[ $case_id == unavailable ]]; then exit 1; fi
tee events | "$CARD"
echo closed
STUB
cat > build/ikaros_menu <<'STUB'
#!/usr/bin/env bash
if [[ ${IKAROS_NO_SPLASH:-0} == 1 ]]; then
    [[ -z ${IKAROS_PREPARATION_PIPE:-} ]] || exit 6
elif [[ ${IKAROS_PREPARATION_PIPE:-} != "$$:"* ]]; then
    exit 7
fi
exec "$MENU" --check-display
STUB
chmod +x build/ikaros_* "$tmp/cmake"
export case_id=ok
run() {
    # Capture by pipe so that the reader must finish before we inspect its log.
    local text
    text=$(./jouer.sh "$@") || return 1
    [[ "$text" == *"IKAROS • menu • dummy"* ]] || return 1
    if [[ ${IKAROS_NO_SPLASH:-0} == 1 || $case_id == unavailable ]]; then
        [[ "$text" != *"closed"* ]]
    else
        [[ "$text" == *"closed"* ]]
    fi
}
run
diff -u <(printf '%s\n' build 1/8 2/8 8/8 menu) events
case_id=retry
run --deck
diff -u <(printf '%s\n' build 1/8 2/8 retry 1/8 2/8 8/8 menu) events
case_id=fail
if run; then exit 1; fi
diff -u <(printf '%s\n' build 1/8 2/8 retry 1/8 2/8) events
case_id=unavailable
run
case_id=ok
IKAROS_NO_SPLASH=1 run
test ! -f local/launcher.cfg
