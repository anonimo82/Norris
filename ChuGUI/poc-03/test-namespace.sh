#!/usr/bin/env bash
# Requires the isolated Linux ALSA build and test-import.sh's valid module.
set -euo pipefail
p=$(cd "$(dirname "$0")" && pwd)
plugin=$(realpath "${2:?pass the valid plugin directory}")
cd "${1:?pass the Linux build directory}"
test -f "$plugin/RegistrationLifetime.chug"
out=$(mktemp -d "$PWD/lifetime-XXXXXXXX")
echo "$out"
g++ -D__LINUX_ALSA__ -D__CK_SNDFILE_NATIVE__ -fno-strict-aliasing \
    -Isrc/core -Isrc/core/lo "$p/namespace-lifetime.cpp" src/core/*.o src/core/lo/*.o \
    -lasound -ldl -lsndfile -lpthread -o "$out/check"
status=0
for mode in startup import retry; do
    log="$out/$mode.log"
    code=0
    timeout 60 "$out/check" "$plugin" "$mode" > "$log" 2>&1 || code=$?
    echo "$mode exit=$code"
    if ((code)); then status=1; continue; fi
    if [[ $mode != import ]]; then
        test "$(grep -c "undefined variable 'missingProbeName'" "$log")" = 10
        test "$(grep -c "undefined type 'RejectedProbe'" "$log")" = 10
    fi
    for marker in REUSED_OK CTOR_OK DTOR_OK; do
        count=$(grep -c "$marker" "$log")
        echo "$marker $count"
        test "$count" = 10
    done
    grep 'SHUTDOWN_OK 10' "$log"
done
exit "$status"
