#!/usr/bin/env bash
# Lists code nothing calls. Usage: submarine/tools/dead-code.sh   (needs cppcheck: sudo apt install cppcheck)
# A hit is a lead, not proof: look up each name before removing it. cppcheck misses calls from inside macros such as
# foreach; the linker only misses inline functions in headers. Functions offered to Lua scripts never show up here.
set -eu
REPO="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
ROOT="$(dirname "$(dirname "$(git -C "$REPO" rev-parse --path-format=absolute --git-common-dir)")")"
BUILD="$ROOT/build-dead"
mkdir -p "$BUILD"
exec 9< "$BUILD"
flock -n 9 || { echo "Another build is using $BUILD. Wait for it to finish." >&2; exit 1; }

cmake -Wno-deprecated -S "$REPO" -B "$BUILD" -G Ninja -DSERIOUS_PROTON_DIR="$ROOT/src-SeriousProton" \
    -DCMAKE_PROJECT_EmptyEpsilon_INCLUDE="$REPO/submarine/version.cmake" -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="-O0 -g0 -ffunction-sections" \
    -DCMAKE_EXE_LINKER_FLAGS="-Wl,--gc-sections,--print-gc-sections" > /dev/null
rm -f "$BUILD/EmptyEpsilon"   # the list comes from the link step, so always link again
cmake --build "$BUILD" --target EmptyEpsilon > "$BUILD/link.log" 2>&1 || { tail -20 "$BUILD/link.log"; exit 1; }

echo "== Never called (linker)"
python3 - "$BUILD" <<'EOF'
import re, subprocess, sys

def demangle(symbols):
    return subprocess.run(["c++filt"], input="\n".join(symbols), capture_output=True, text=True, check=True).stdout.splitlines()

build = sys.argv[1]
table = subprocess.run(["nm", build + "/EmptyEpsilon"], capture_output=True, text=True, check=True).stdout
live = set(demangle([line.split()[-1] for line in table.splitlines()]))
removed = {}
for line in open(build + "/link.log", errors="replace"):
    match = re.search(r"removing unused section '\.text\.([^'\[]+)[^']*' in file '.*EmptyEpsilon\.dir/(src/[^']+)\.o'", line)
    if match:
        removed[match[1]] = match[2]
library = re.compile(r"::~|std::|glm::|convert<|call<|^(P<|PVector|Piterator|PObject|__gnu|nlohmann|i18n|sp::|string::|operator )")
for (symbol, source), name in zip(removed.items(), demangle(removed)):
    if name not in live and not library.search(name.split("(")[0]):
        print(f"{source}: {name}")
EOF

echo "== Never used (cppcheck)"
cppcheck --enable=unusedFunction --language=c++ --max-configs=1 -q -I "$REPO/src" --template='{file}:{line}: {message}' "$REPO/src" 2>&1 |
    grep "never used" | sed "s#$REPO/##" | sort -u
