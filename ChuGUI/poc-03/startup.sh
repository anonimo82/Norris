#!/usr/bin/env bash
# Compare loading only, with identical ChucK source and audio configuration.
set -euo pipefail
w=$(realpath "${1:?pass the core build directory}")
reg=$(realpath "${2:?pass a registration.sh output directory}")
out=$(mktemp -d "$w/startup-XXXXXXXX")
echo "$out"
cd "$out"
mkdir empty
echo "depth=${DEPTH:-3}" > options.txt
echo '1::second => now; <<< "BASE_OK" >>>;' > base.ck
sha256sum "$w/src/chuck" "$w/owner/out/chugins/"*.chug "$reg"/{0,1,4}/*.chug base.ck > inputs.sha256
for pass in 1 2; do
    for test in off empty 0 1 4 loaded; do
        mode=on
        path=$out/empty
        case $test in
            off) mode=off ;;
            empty) ;;
            loaded) path=$w/owner/out/chugins ;;
            *) path=$reg/$test ;;
        esac
        log=$pass-$test.log
        code=0
        timeout -k 3 30 env QT_QPA_PLATFORM=xcb LD_PRELOAD=liblsan.so.0 \
            LSAN_OPTIONS=exitcode=23:fast_unwind_on_malloc=0:malloc_context_size=${DEPTH:-3} \
            "$w/src/chuck" --chugin-path-packages: --chugin-path-user: \
            --chugin-path-system:"$path" --chugin-load:"$mode" \
            --srate:48000 --bufsize:256 --in:0 --out:2 base.ck > "$log" 2>&1 || code=$?
        echo "$log exit=$code" >> status.txt
        [[ $code == 0 || $code == 23 ]]
        grep -q BASE_OK "$log"
        if grep -Eq 'Too many leaks|POC_FAIL|POC_QT_QUIT_OK' "$log"; then exit 2; fi
        case $test in
            0|1|4) grep -q "REGISTERED $test" "$log" ;;
            loaded) grep -q POC_HOOK_RELEASED "$log" ;;
            *) if grep -Eq 'REGISTERED|POC_HOOK' "$log"; then exit 3; fi ;;
        esac
    done
done
