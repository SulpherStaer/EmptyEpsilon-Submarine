#!/usr/bin/env bash
# Smoke test: a headless server on a scenario, station clients and one main-menu client run for a while, then every
# log line that looks like a problem is printed. Windows open on your desktop; no clicks are sent.
# Usage: submarine/tools/smoke-test.sh [data dir] [seconds] [scenario] [crew positions...]
#   data dir: where resources/, scripts/ and packs/ are read from (default: this repo; use a git-archive export to
#   test only what is committed). Positions are autoconnect numbers: 1 Helms ... 16 main screen (default 1 2 3 4 5 8 9 16).
set -u
SELF="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
ROOT="$(dirname "$(dirname "$(git -C "$SELF" rev-parse --path-format=absolute --git-common-dir)")")"
REPO="${1:-$SELF}"; SECS="${2:-25}"; SCEN="${3:-scenario_90_submarine.lua}"; shift 3 2>/dev/null || shift $#
POS=("$@"); [ ${#POS[@]} -eq 0 ] && POS=(1 2 3 4 5 8 9 16)
BIN="$ROOT/build/EmptyEpsilon"
OUT="$(mktemp -d)"   # logs stay here for reading; separate HOME per process keeps your real EE options untouched
echo "logs: $OUT"
MUTE=(music_enabled=0 music_volume=0 sound_volume=0)
if ss -ltn | grep -q ':35666 '; then echo "port busy"; exit 2; fi
cd "$REPO" || exit 2
PIDS=()
HOME="$OUT/hs" "$BIN" headless="$SCEN" "${MUTE[@]}" > "$OUT/server.log" 2>&1 & PIDS+=($!)
sleep 3
for p in "${POS[@]}"; do
  HOME="$OUT/c$p" "$BIN" autoconnect="$p" autoconnect_address=127.0.0.1 fullscreen=0 "${MUTE[@]}" > "$OUT/client$p.log" 2>&1 & PIDS+=($!)
done
HOME="$OUT/menu" "$BIN" fullscreen=0 "${MUTE[@]}" > "$OUT/menu.log" 2>&1 & PIDS+=($!)
sleep "$SECS"
ALIVE=""; for pid in "${PIDS[@]}"; do kill -0 "$pid" 2>/dev/null || ALIVE+=" died:$pid"; done
kill "${PIDS[@]}" 2>/dev/null; sleep 1; kill -9 "${PIDS[@]}" 2>/dev/null
echo "clients joined: $(grep -c 'New client' "$OUT/server.log") of ${#POS[@]}; scenario loaded: $(grep -c "Load script: $SCEN" "$OUT/server.log")"
for p in "${POS[@]}"; do grep -q 'PlayerSpaceship from server replication' "$OUT/client$p.log" || echo "client $p never got the ship"; done
echo "processes:${ALIVE:- all alive}"
grep -HinE 'error|warn|fail|not found|could not|cannot|unable|nil value|traceback|missing' "$OUT"/*.log | grep -v 'hardware.ini not found' | sort | uniq -c | sort -rn | head -80
