#!/usr/bin/env bash
# Real binaries, deliberately nonexistent SDL video driver. No GPU or real profile.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
mkdir local
export SDL_VIDEO_DRIVER=ikaros_test_no_display SDL_AUDIO_DRIVER=dummy
vk=$1
gl=$2
expect_startup() {
    local expected=$1 status=0
    shift
    "$@" >log 2>&1 || status=$?
    if [[ $status != "$expected" ]] || ! grep -Fq ikaros_test_no_display log; then
        cat log >&2
        echo "Unexpected startup status $status for $*" >&2
        exit 1
    fi
    cmp before local/launcher.cfg
}
reject_fallback() {
    if "$gl" --fallback-gl >log 2>&1 || ! grep -Fq 'Configuration OpenGL invalide' log; then
        cat log >&2
        exit 1
    fi
    cmp before local/launcher.cfg
}
for mode in 2 1; do
    printf 'renderer=%s\nengine=1\nmap=0\nsite=8\ncamera=3\n' "$mode" >local/launcher.cfg
    cp local/launcher.cfg before
    if [[ $mode == 2 ]]; then
        expect_startup 75 "$vk" --configured
        expect_startup 1 "$gl" --fallback-gl
        expect_startup 1 "$gl" --deck --fallback-gl
    else
        expect_startup 1 "$vk" --configured
        reject_fallback
    fi
done
# The saved plan could change between the original process and a retry.
# Reject exclusive activities before SDL, even with Auto selected.
for exclusive in activity=10 activity=11 activity=12 activity=13 streetId=2885; do
    printf 'renderer=2\nengine=1\nmap=0\n%s\n' "$exclusive" >local/launcher.cfg
    cp local/launcher.cfg before
    reject_fallback
done
# Explicit CLI and benchmarks must not emit the launcher's retry code.
expect_startup 1 "$vk" --medium --paris
expect_startup 1 "$vk" --extreme-110 --paris 42
expect_startup 1 "$vk" --benchmark-canal --offscreen
expect_startup 1 "$vk" --benchmark-profils-perth --extremes-110
expect_startup 1 "$vk" --extreme-125 --paris 42
expect_startup 1 "$vk" --extreme-150 --lac
expect_startup 1 "$vk" --perth --extreme
expect_startup 1 "$vk" --cinematic --paris 43
expect_startup 1 "$vk" --medium --paris 44
expect_startup 1 "$vk" --medium --paris 49
expect_startup 1 "$vk" --medium --paris 51
expect_startup 1 "$vk" --benchmark-paris --medium
