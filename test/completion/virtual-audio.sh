#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Run only against a private PipeWire server and a disposable Pulse sink.
set -eu
ulimit -c 0
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
export HOME="$root" XDG_RUNTIME_DIR="$root" XDG_CONFIG_HOME="$root/config"
export XDG_STATE_HOME="$root/state" XDG_CACHE_HOME="$root/cache"
export PIPEWIRE_RUNTIME_DIR="$root" PIPEWIRE_REMOTE=pipewire-0
export PULSE_SERVER="unix:$root/pulse/native"
export GIO_USE_VFS=local
mkdir -p "$XDG_CONFIG_HOME/wireplumber/wireplumber.conf.d"
cat >"$XDG_CONFIG_HOME/wireplumber/wireplumber.conf.d/test.conf" <<CONF
wireplumber.profiles = {
  main = {
    hardware.audio = disabled
    hardware.bluetooth = disabled
    hardware.video-capture = disabled
  }
}
CONF
dbus-run-session -- bash -seu -- "$@" <<'SESSION'
pids=()
cleanup() {
    for pid in "${pids[@]}"; do kill "$pid" 2>/dev/null || true; done
    wait || true
}
trap cleanup EXIT
pipewire >"$HOME/core.log" 2>&1 & pids+=($!)
wireplumber >"$HOME/session.log" 2>&1 & pids+=($!)
pipewire-pulse >"$HOME/pulse.log" 2>&1 & pids+=($!)
for i in {1..50}; do
    if pactl info >/dev/null 2>&1; then break; fi
    sleep .1
done
export PULSE_SINK=miniAudicleTest
pactl load-module module-null-sink sink_name="$PULSE_SINK" rate=48000 channels=2 >/dev/null || {
    cat "$HOME"/*.log >&2
    exit 1
}
for i in {1..50}; do
    sinks=$(pactl list short sinks | cut -f2)
    if [[ $sinks == "$PULSE_SINK" ]]; then break; fi
    sleep .1
done
if [[ $sinks != "$PULSE_SINK" ]]; then
    echo "Expected only the private test sink, got $sinks" >&2
    exit 1
fi
timeout 20 "$@"
SESSION
