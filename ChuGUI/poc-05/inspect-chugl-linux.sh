#!/usr/bin/env bash
# Read-only source inspection; no clone, install, build or source modification.
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
root=$(git -C "$here" rev-parse --show-toplevel)
if [[ $# -gt 1 ]]; then echo "Usage: bash $0 [ChuGL checkout]" >&2; exit 2; fi
if [[ $# -eq 1 ]]; then
    candidates=("$1")
else
    candidates=()
    while IFS= read -r -d '' p; do candidates+=("$p"); done < <(
        find "$(dirname "$root")" -maxdepth 3 -type d -iname chugl -print0
    )
fi
valid=()
for p in "${candidates[@]}"; do
    if [[ -f "$p/src/app.cpp" && -f "$p/src/ChuGL.cpp" && -f "$p/src/sync.cpp" ]] &&
       git -C "$p" rev-parse --show-toplevel >/dev/null 2>&1; then
        valid+=("$p")
    fi
done
if [[ ${#valid[@]} -ne 1 ]]; then
    printf 'BLOCKED: expected one ChuGL checkout, found %s\n' "${#valid[@]}"
    printf '%s\n' "${valid[@]}"
    echo "Run again with the exact checkout directory as argument."
    exit 2
fi
p=$(cd -- "${valid[0]}" && pwd)
echo '=== ChuGL checkout ==='
printf 'Directory: %s\n' "$p"
git -C "$p" rev-parse HEAD
git -C "$p" branch --show-current
git -C "$p" status --short
echo '=== Recorded revision 59e7d2ce ==='
if git -C "$p" cat-file -e '59e7d2ce^{commit}' 2>/dev/null; then
    git -C "$p" rev-parse '59e7d2ce^{commit}'
    git -C "$p" diff --stat 59e7d2ce HEAD -- src/app.cpp src/ChuGL.cpp src/sync.cpp
else
    echo 'Historical revision not available locally'
fi
echo '=== Source fingerprints ==='
sha256sum "$p/src/app.cpp" "$p/src/ChuGL.cpp" "$p/src/sync.cpp"
echo '=== Hook and frame-loop sites ==='
grep -nE 'create_main_thread_hook|hook->(activate|deactivate)|App::(init|start|end)|remove_all_shreds|glfw(WindowShouldClose|WaitEvents|PollEvents)|Sync_(WaitOnUpdateDone|SignalUpdateDone)|gameLoopConditionVar|shouldRender|nanotime_step|Event_Broadcast|hookActivated|registeredShreds' \
    "$p/src/app.cpp" "$p/src/ChuGL.cpp" "$p/src/sync.cpp" || true
echo '=== Local source modifications ==='
git -C "$p" diff --stat HEAD -- src/app.cpp src/ChuGL.cpp src/sync.cpp
echo 'INSPECTION COMPLETE (not a runtime test)'
