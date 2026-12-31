#!/usr/bin/env bash
# POC-05 partial Qt Widgets test. No package installation or core changes.
set -Eeuo pipefail
export LC_ALL=C
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
logdir=$(mktemp -d "${TMPDIR:-/tmp}/chugui-poc05-qt.XXXXXXXX")
printf 'Evidence directory: %s\n' "$logdir"
exec > >(tee "$logdir/run.log") 2>&1
trap 'rc=$?; printf "RUNNER_EXIT=%s\n" "$rc"; printf "%s\n" "$rc" > "$logdir/exit-code.txt"' EXIT
fail() { printf 'BLOCKED/FAIL: %s\n' "$*" >&2; exit 1; }
for cmd in g++ pkg-config timeout xvfb-run xauth git sha256sum grep; do
    command -v "$cmd" >/dev/null || fail "missing $cmd"
done
printf 'UTC: '; date -u +%FT%TZ
uname -a
g++ --version
pkg-config --exists Qt6Widgets || fail 'Qt6Widgets development files unavailable (pkg-config)'
printf 'Qt6Widgets: '; pkg-config --modversion Qt6Widgets
src="$here/qt_loop_test.cpp"
[[ -f "$src" ]] || fail "missing $src"
git -C "$here" rev-parse HEAD
git -C "$here" status --short
sha256sum "$src" "$here/run-qt-linux.sh"
# pkg-config output is compiler flags, split into individual arguments.
read -r -a qt_cflags <<< "$(pkg-config --cflags Qt6Widgets)"
read -r -a qt_libs <<< "$(pkg-config --libs Qt6Widgets)"
timeout -k 5s 120s g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -fPIC -pthread \
    "${qt_cflags[@]}" "$src" -o "$logdir/qt_loop_test" "${qt_libs[@]}"
# Explicit X11/xcb test: no automatic offscreen/Wayland fallback.
if ! timeout -k 5s 30s xvfb-run -a env QT_QPA_PLATFORM=xcb "$logdir/qt_loop_test" > "$logdir/qt.log" 2>&1; then
    cat "$logdir/qt.log"
    fail 'Qt execution failed or timed out'
fi
cat "$logdir/qt.log"
checks=$(grep -c '^PASS ' "$logdir/qt.log" || true)
[[ "$checks" == 22 ]] || fail "expected 22 PASS lines, observed $checks"
[[ $(grep -c '^POC-05 QT MODEL PASS 22 checks; peer simulated$' "$logdir/qt.log" || true) == 1 ]] || fail 'missing or duplicated final marker'
printf 'POC-05 QT PARTIAL: 22/22 PASS (peer simulated; full gate PENDING)\n'
