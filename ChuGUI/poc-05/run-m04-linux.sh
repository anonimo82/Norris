#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
out=$(mktemp -d "${TMPDIR:-/tmp}/chugui-m04.XXXXXXXX")
echo "Evidence directory: $out"
exec > >(tee "$out/run.log") 2>&1
trap 'rc=$?; echo "RUNNER_EXIT=$rc"' EXIT
for c in g++ pkg-config xvfb-run xauth timeout; do
    command -v "$c" >/dev/null || { echo "BLOCKED: missing $c"; exit 1; }
done
pkg-config --exists Qt6Widgets glfw3 || { echo "BLOCKED: Qt6Widgets or glfw3 development package missing"; exit 1; }
git -C "$here" rev-parse HEAD
sha256sum "$here/m04_qt_glfw_test.cpp" "$here/run-m04-linux.sh"
pkg-config --modversion Qt6Widgets glfw3
g++ --version
read -r -a flags <<< "$(pkg-config --cflags Qt6Widgets glfw3)"
read -r -a libs <<< "$(pkg-config --libs Qt6Widgets glfw3)"
timeout -k 5s 120s g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -fPIC -pthread "${flags[@]}" "$here/m04_qt_glfw_test.cpp" -o "$out/probe" "${libs[@]}"
timeout -k 5s 30s xvfb-run -a env QT_QPA_PLATFORM=xcb "$out/probe" >"$out/probe.log" 2>&1 || { cat "$out/probe.log"; exit 1; }
cat "$out/probe.log"
[[ $(grep -c '^PASS ' "$out/probe.log" || true) == 7 ]]
[[ $(grep -c '^M04 TOOLKIT PARTIAL PASS 7 checks$' "$out/probe.log" || true) == 1 ]]
echo 'M04 TOOLKIT PROBE: 7/7 PASS; ChuGL integration PENDING'
