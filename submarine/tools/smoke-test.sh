#!/usr/bin/env bash
# Smoke test: a headless server on a scenario, a client for every station and one for the main menu run for a while.
# Then it prints every log line that looks like a problem, and puts a picture of every screen in one sheet: look at it,
# because a blank station logs nothing. No windows open. Linux only; needs gcc, SDL2's headers, curl and Pillow.
# Usage: submarine/tools/smoke-test.sh [data dir] [seconds] [scenario] [crew positions...]
#   data dir: where resources/, scripts/ and packs/ are read from (default: this repo; use a git-archive export to
#   test only what is committed). Positions are autoconnect numbers: 1 Helms ... 15 Ship's log, 16 main screen (default: all).
set -u
SELF="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
ROOT="$(dirname "$(dirname "$(git -C "$SELF" rev-parse --path-format=absolute --git-common-dir)")")"
REPO="${1:-$SELF}"; SECS="${2:-25}"; SCEN="${3:-scenario_90_submarine.lua}"; shift 3 2>/dev/null || shift $#
POS=("$@"); [ ${#POS[@]} -eq 0 ] && mapfile -t POS < <(seq 16)
BIN="${EE_BINARY:-$ROOT/build/EmptyEpsilon}"
OUT="$(mktemp -d)"   # logs stay here for reading; separate HOME per process keeps your real EE options untouched
echo "logs: $OUT"
MUTE=(music_enabled=0 music_volume=0 sound_volume=0)
if ss -ltn | grep -qE ':(35666|8080) '; then echo "port 35666 or 8080 busy"; exit 2; fi
gcc -shared -fPIC -o "$OUT/screenshot.so" "$SELF/submarine/tools/screenshot.c" -ldl -lSDL2 || exit 2
cd "$REPO" || exit 2
PIDS=()
start_client() {  # name, then the game's options
  HOME="$OUT/$1" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy LD_PRELOAD="$OUT/screenshot.so" \
    SCREENSHOT="$OUT/$1.ppm" SCREENSHOT_AFTER="$((SECS - 5))" \
    "$BIN" "${@:2}" fullscreen=0 "${MUTE[@]}" > "$OUT/$1.log" 2>&1 & PIDS+=($!)
}
HOME="$OUT/hs" "$BIN" headless="$SCEN" httpserver=8080 "${MUTE[@]}" > "$OUT/server.log" 2>&1 & PIDS+=($!)
sleep 3
for p in "${POS[@]}"; do start_client "client$p" autoconnect="$p" autoconnect_address=127.0.0.1; done
start_client menu
# Something to read on the Ship's log station.
curl -s -m 5 --data-binary 'getPlayerShip(-1):addToShipLog("Smoke test: this line has to be readable", "White")' http://127.0.0.1:8080/exec.lua > "$OUT/exec.log"
sleep "$SECS"
ALIVE=""; for pid in "${PIDS[@]}"; do kill -0 "$pid" 2>/dev/null || ALIVE+=" died:$pid"; done
kill "${PIDS[@]}" 2>/dev/null; sleep 1; kill -9 "${PIDS[@]}" 2>/dev/null
echo "clients joined: $(grep -c 'New client' "$OUT/server.log") of ${#POS[@]}; scenario loaded: $(grep -c "Load script: $SCEN" "$OUT/server.log")"
for p in "${POS[@]}"; do grep -q 'PlayerSpaceship from server replication' "$OUT/client$p.log" || echo "client $p never got the ship"; done
echo "processes:${ALIVE:- all alive}"
python3 - "$OUT" menu "${POS[@]/#/client}" <<'EOF'
import os, sys
from PIL import Image, ImageDraw
folder, names = sys.argv[1], sys.argv[2:]
sheet = Image.new("RGB", (4 * 800, (len(names) + 3) // 4 * 450))
for index, name in enumerate(names):
    path = f"{folder}/{name}.ppm"
    if not os.path.exists(path):
        print(f"no picture of {name}")
        continue
    picture = Image.open(path).resize((800, 450))
    ImageDraw.Draw(picture).text((4, 4), name, fill="white", stroke_width=2, stroke_fill="black", font_size=20)
    sheet.paste(picture, (index % 4 * 800, index // 4 * 450))
sheet.save(f"{folder}/sheet.png")
print(f"pictures: {folder}/sheet.png")
EOF
FOUND="$(grep -HinE 'error|warn|fail|not found|could not|cannot|unable|nil value|traceback|missing' "$OUT"/*.log | grep -v 'hardware.ini not found' | sort | uniq -c | sort -rn)"
[ -z "$FOUND" ] || { head -80 <<< "$FOUND"; exit 1; }
[ -z "$ALIVE" ]
