#!/usr/bin/env bash
# Linux CLI, kit with lifecycle.patch followed by ownership.patch.
set -euo pipefail
p=$(cd "$(dirname "$0")" && pwd)
cli=$(realpath "${1:?CLI}")
plugins=$(realpath "${2:?isolated chugin directory}")
out=$(mktemp -d "$PWD/linux-leaks-XXXXXXXX")
echo "$out"
cd "$out"
exec > summary.log 2>&1
sha256sum "$cli" "$plugins/ChuGUI_POC.chug" "$p/cycles.ck" "$p/compare-linux-leaks.sh"
sed -e 's/300 => int expected;/Std.atoi(me.arg(0)) => int count; count*3 => int expected;/' \
    -e 's/me.args()==0/me.args()==1/' -e 's/302 => expected;/2 +=> expected;/' \
    -e 's/i<=100/i<=count/' "$p/cycles.ck" > series.ck
echo '1::second => now; <<< "BASE_OK" >>>;' > base.ck
run_case() {
    local name=$1 script=$2 load=$3 n=$4 extra=$5 code=0 file=$1.log
    timeout -k 3 150 env QT_QPA_PLATFORM=xcb LD_PRELOAD=liblsan.so.0 \
        LSAN_OPTIONS=exitcode=23:fast_unwind_on_malloc=0:malloc_context_size=12:max_leaks=0 \
        "$cli" --chugin-path-packages: --chugin-path-user: --chugin-path-system:"$plugins" \
        --chugin-load:"$load" --srate:48000 --bufsize:256 --in:0 --out:2 "$script" >"$file" 2>&1 || code=$?
    echo "$name exit=$code"
    grep -E 'BASE_OK|POC_|CYCLES_OK|EVENT_OK|CONTROL_NO_EVENT|TOTAL_RELEASED|SUMMARY:' "$file" || true
    if grep -Eq 'Too many leaks|POC_FAIL|WRONG_THREAD|fatal error' "$file"; then return 1; fi
    if [[ $code == 23 ]]; then grep -q 'SUMMARY: LeakSanitizer:' "$file"; else [[ $code == 0 ]]; fi
    if [[ $load == on ]]; then grep -q POC_HOOK_RELEASED "$file"; else ! grep -q POC_HOOK_RELEASED "$file" || return 1; fi
    if [[ $script == base.ck ]]; then
        grep -q BASE_OK "$file"
    else
        grep -q "CYCLES_OK $n $((3*n+extra)) " "$file"
        grep -q "TOTAL_RELEASED $n $n failed=0" "$file"
        grep -q POC_QT_QUIT_OK "$file"
        if [[ $extra == 2 ]]; then grep -q EVENT_OK "$file"; else grep -q CONTROL_NO_EVENT "$file"; fi
    fi
}
run_case bare base.ck off 0 0
run_case loaded base.ck on 0 0
for n in 0 1 100 300; do
    run_case control-$n series.ck:$n:control on "$n" 0
    run_case event-$n series.ck:$n on "$n" 2
done
echo MEASUREMENTS_COMPLETE
