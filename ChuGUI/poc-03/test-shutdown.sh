#!/usr/bin/env bash
# Run with the isolated Linux ALSA build. Preserve the full unsuppressed report.
set -euo pipefail
p=$(cd "$(dirname "$0")" && pwd)
cd "${1:?pass the build directory containing src/core}"
out=$(mktemp -d "$PWD/shutdown-XXXXXXXX")
echo "$out"
flags=()
if [[ ${2:-} == asan ]]; then flags=(-fsanitize=address -no-pie); fi
g++ -D__LINUX_ALSA__ -D__CK_SNDFILE_NATIVE__ -fno-strict-aliasing "${flags[@]}" \
    -Isrc/core -Isrc/core/lo "$p/shutdown-lifetime.cpp" src/core/*.o src/core/lo/*.o \
    -lasound -ldl -lsndfile -lpthread -o "$out/check"
# Invalid accesses and leaks have separate checks.
for mode in windows 1 10; do
    log="$out/$mode.log"
    timeout 90 env ASAN_OPTIONS=detect_leaks=0 "$out/check" "$mode" > "$log" 2>&1
    if [[ $mode == windows ]]; then
        grep WINDOW_OK "$log"
        grep RESIZE_OK "$log"
    else
        test "$(grep -c BASE_OK "$log")" = "$mode"
        grep "SHUTDOWN_OK $mode" "$log"
    fi
done
if (( ${#flags[@]} )); then exit 0; fi
status=0
for n in 1 10; do
    log="$out/leaks-$n.log"
    code=0
    timeout 90 env LD_PRELOAD=liblsan.so.0 \
        LSAN_OPTIONS=exitcode=23:fast_unwind_on_malloc=0:malloc_context_size=3 \
        "$out/check" "$n" > "$log" 2>&1 || code=$?
    grep "SHUTDOWN_OK $n" "$log"
    if (( code )); then
        grep 'SUMMARY: LeakSanitizer:' "$log"
        status=1
    fi
done
exit "$status"
