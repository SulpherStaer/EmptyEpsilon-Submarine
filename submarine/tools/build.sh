#!/usr/bin/env bash
# Builds the Linux game in build/ next to this repo. Two builds at once in one folder break each other, so a second one
# stops with an error. Usage: submarine/tools/build.sh [extra options for cmake --build]
set -eu
REPO="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
ROOT="$(dirname "$(dirname "$(git -C "$REPO" rev-parse --path-format=absolute --git-common-dir)")")"
BUILD="$ROOT/build"
mkdir -p "$BUILD"
exec 9< "$BUILD"
flock -n 9 || { echo "Another build is using $BUILD. Wait for it to finish." >&2; exit 1; }

cmake -S "$REPO" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DSERIOUS_PROTON_DIR="$ROOT/src-SeriousProton" \
    -DCMAKE_PROJECT_EmptyEpsilon_INCLUDE="$REPO/submarine/version.cmake"
cmake --build "$BUILD" "$@"
