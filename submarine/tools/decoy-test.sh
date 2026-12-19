#!/usr/bin/env bash
# Checks in a real game, without a window, what homing torpedoes do with a decoy. Usage: submarine/tools/decoy-test.sh
# Exit 0 when a torpedo hits the other side's decoy, with and without a sub that fired it, and passes its own side's.
set -u
REPO="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
ROOT="$(dirname "$(dirname "$(git -C "$REPO" rev-parse --path-format=absolute --git-common-dir)")")"
if ss -ltn | grep -qE ':(35666|8080) '; then echo "port 35666 or 8080 busy"; exit 2; fi
OUT="$(mktemp -d)"
cd "$REPO" || exit 2
HOME="$OUT" "${EE_BINARY:-$ROOT/build/EmptyEpsilon}" headless=scenario_90_submarine.lua httpserver=8080 > "$OUT/log" 2>&1 &
SERVER=$!
trap 'kill "$SERVER" 2>/dev/null; wait "$SERVER" 2>/dev/null; rm -rf "$OUT"' EXIT
run_lua() { curl -s -m 10 --data-binary @- http://127.0.0.1:8080/exec.lua; }
sleep 4

run_lua <<'EOF'
local sub = getPlayerShip(-1)
for _index, object in ipairs(getAllObjects()) do
    if object ~= sub then object:destroy() end
end
seabedClear()
sub:setFaction("Human Navy"):setPosition(0, 0):setRotation(0):commandTargetRotation(0)
sub:setTubeLoadTime(0, 0.1):setWeaponStorage("Homing", 4):commandLoadTube(0, "Homing")
Decoy():setCallSign("FIRED"):setFaction("Kraylor"):setPosition(600, 0):setLifetime(300)
for name, faction in pairs({OWNERLESS = "Kraylor", FRIENDLY = "Human Navy"}) do
    local y = name == "FRIENDLY" and 10000 or -10000
    Decoy():setCallSign(name):setFaction(faction):setPosition(600, y):setLifetime(300)
    HomingMissile():setFaction("Human Navy"):setPosition(0, y):setRotation(0)
end
EOF
sleep 2
run_lua <<'EOF'
local sub = getPlayerShip(-1)
sub:commandFireTube(0, 0)
EOF
sleep 25
LEFT="$(run_lua <<'EOF'
local left = {}
for _index, object in ipairs(getAllObjects()) do
    if object.typeName == "Decoy" then left[#left + 1] = object:getCallSign() end
end
table.sort(left)
return table.concat(left, " ")
EOF
)"
if [ "$LEFT" = '"FRIENDLY"' ]; then echo "ok"; exit 0; fi
echo "Decoys left: $LEFT. Only FRIENDLY should be."
exit 1
