#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
case "$(uname -s):$(uname -m)" in
    Darwin:arm64|Darwin:x86_64)
        platform=macos-universal
        sha=ea7af2e8c71116721834d444bd72482729ca60070639866058ecda3befb068a5
        ;;
    Linux:x86_64)
        platform=linux-x86_64
        sha=e36ec7d62256f8448fe21366d0d78a3f1639385c1275a35d1dac6d6df73da004
        ;;
    Linux:aarch64)
        platform=linux-aarch64
        sha=0ed843be86c5472cccbdcb787992d2f72a9852163d37d12e5c7b09add5b88b72
        ;;
    *)
        printf '%s\n' 'No packaged wgpu-native library for this platform.' >&2
        exit 1
        ;;
esac

dir="$root/build/development/wgpu"
library="$dir/libwgpu_native.a"
mkdir -p "$dir"
check() {
    printf '%s  %s\n' "$sha" "$1" | shasum -a 256 -c - >/dev/null
}
if [[ ! -f $library ]] || ! check "$library"; then
    temporary=$(mktemp "$dir/wgpu.XXXXXXXX")
    trap 'rm -f -- "$temporary"' EXIT
    revision=03a6cda2c324a66228ad7b3f5e560c23a93399e4
    curl -fsSL --retry 2 -o "$temporary" \
        "https://raw.githubusercontent.com/ccrma/webgpu-distribution/$revision/lib/$platform/libwgpu_native.a"
    check "$temporary"
    mv -f -- "$temporary" "$library"
fi
printf 'wgpu-native: %s\n' "$library"
