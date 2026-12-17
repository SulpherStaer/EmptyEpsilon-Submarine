#!/usr/bin/env bash
# Starts a local test game: a headless server plus Sonar and Helms windows side by side at 1600x900.
# Usage: submarine/tools/run-test.sh [scenario file]   (default: scenario_91_seabed_test.lua)
# Close either window or press Ctrl-C here to stop everything.
set -u
SCENARIO="${1:-scenario_91_seabed_test.lua}"
REPO="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
ROOT="$(dirname "$(dirname "$(git -C "$REPO" rev-parse --path-format=absolute --git-common-dir)")")"
BINARY="$ROOT/build/EmptyEpsilon"
MUTE=(music_enabled=0 music_volume=0 sound_volume=0)  # test runs are silent
STATE="$(mktemp -d)"   # separate HOME per process, so test runs never touch your real EE options
if ss -ltn | grep -q ':35666 '; then
    echo "Port 35666 is in use: another EE server is running. Stop it first." >&2
    exit 1
fi
cd "$REPO" || exit 1
trap 'kill $(jobs -p) 2>/dev/null; rm -rf "$STATE"' EXIT
HOME="$STATE/server" "$BINARY" headless="$SCENARIO" httpserver=8080 "${MUTE[@]}" > "$STATE/server.log" 2>&1 &
sleep 3
start_client() {  # crew position number (1 Helms, 4 Science/Sonar), window x offset, UI theme (see README)
    HOME="$STATE/client$1" "$BINARY" autoconnect="$1" autoconnect_address=127.0.0.1 fullscreen=0 guitheme="$3" "${MUTE[@]}" > "$STATE/client$1.log" 2>&1 &
    local pid=$!
    local window
    window="$(xdotool search --sync --all --pid "$pid" --name EmptyEpsilon | head -1)"  # --all: pid AND name, not any window titled EmptyEpsilon
    xdotool windowsize "$window" 1600 900 windowmove "$window" "$2" 0
}
start_client 4 0 amber
start_client 1 1920 default
echo "Running $SCENARIO. Sonar on the left, Helms on the right. Ctrl-C to stop."
wait -n
