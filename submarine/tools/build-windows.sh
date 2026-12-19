#!/usr/bin/env bash
# Cross-compiles a Windows build on Linux and zips it: build-win/ next to this repo, zip in dist/.
# Needs: mingw-w64 (sudo apt install mingw-w64), cmake, ninja, zip. Test the result with wine (see README).
# Uses EE's own cmake/mingw.toolchain (32-bit). MinSizeRel because SeriousProton forces -flto for Release and
# RelWithDebInfo, and gcc 13's mingw LTO link fails with duplicate destructor thunks; the -O2 flags keep it fast.
set -eu
REPO="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
ROOT="$(dirname "$(dirname "$(git -C "$REPO" rev-parse --path-format=absolute --git-common-dir)")")"
BUILD="$ROOT/build-win"
STAGE="$BUILD/stage"
GCC_DLLS="/usr/lib/gcc/i686-w64-mingw32/$(ls /usr/lib/gcc/i686-w64-mingw32 | grep posix | sort -V | tail -1)"
NAME="EmptyEpsilon-Submarine-$(git -C "$REPO" rev-parse --short HEAD)-windows"

mkdir -p "$BUILD"
exec 9< "$BUILD"
flock -n 9 || { echo "Another build is using $BUILD. Wait for it to finish." >&2; exit 1; }

cmake -S "$REPO" -B "$BUILD" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$REPO/cmake/mingw.toolchain" \
    -DSERIOUS_PROTON_DIR="$ROOT/src-SeriousProton" \
    -DCMAKE_PROJECT_EmptyEpsilon_INCLUDE="$REPO/submarine/version.cmake" \
    -DCMAKE_BUILD_TYPE=MinSizeRel -DCMAKE_CXX_FLAGS_MINSIZEREL="-O2 -DNDEBUG" -DCMAKE_C_FLAGS_MINSIZEREL="-O2 -DNDEBUG"
cmake --build "$BUILD" --target EmptyEpsilon script_reference
rm -rf "$STAGE"
cmake --install "$BUILD" --prefix "$STAGE"
cp "$REPO/cmake/_win32/SDL2-2.0.16/i686-w64-mingw32/bin/SDL2.dll" \
    "$GCC_DLLS/libstdc++-6.dll" "$GCC_DLLS/libgcc_s_dw2-1.dll" \
    /usr/i686-w64-mingw32/lib/libwinpthread-1.dll "$STAGE/"
cp "$REPO/LICENSE" "$REPO/submarine/CHANGELOG.md" "$STAGE/"
mkdir -p "$STAGE/logs"   # the server writes its game state log here and warns when the folder is missing
mkdir -p "$ROOT/dist"
rm -f "$ROOT/dist/$NAME.zip"
(cd "$BUILD" && rm -rf "$NAME" && mv stage "$NAME" && zip -qr "$ROOT/dist/$NAME.zip" "$NAME" && mv "$NAME" stage)
echo "$ROOT/dist/$NAME.zip"
