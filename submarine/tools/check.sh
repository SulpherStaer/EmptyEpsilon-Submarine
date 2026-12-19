#!/usr/bin/env bash
# Checks one file against submarine/guides/*.md. Usage: submarine/tools/check.sh <file>
# Prints findings; exit 1 if any. Files that exist at the release tag are upstream: the style rules only check our added
# lines there. luacheck and the compiler check every file whole.
# Expects the workspace layout: <root>/src-EmptyEpsilon (this repo), <root>/src-SeriousProton, <root>/build.
[ $# -eq 1 ] || { echo "usage: check.sh <file>"; exit 2; }
TAG="EE-2024.12.08"
SELF="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"  # this repo, or a worktree of it
ROOT="$(dirname "$(dirname "$(git -C "$SELF" rev-parse --path-format=absolute --git-common-dir)")")"
FILE="$(realpath -m "$1")"
[ -f "$FILE" ] || exit 0
FINDINGS=""
add() { FINDINGS+="- $1"$'\n'; }

REPO=""; UPSTREAM=0
case "$FILE" in "$SELF"/*) REPO="$SELF";; "$ROOT"/src-SeriousProton/*) REPO="$ROOT/src-SeriousProton";; *) exit 0;; esac  # not our code
if [ -n "$REPO" ] && git -C "$REPO" cat-file -e "$TAG:${FILE#$REPO/}" 2>/dev/null; then UPSTREAM=1; fi

added_lines() {  # our lines only: the diff for upstream files, the whole file otherwise
    if [ "$UPSTREAM" = 1 ]; then git -C "$REPO" diff -U0 "$TAG" -- "$FILE" | grep '^+' | grep -v '^+++' | cut -c2-
    else cat "$FILE"; fi
}

case "$FILE" in
*.lua)
    OUT="$(luac5.3 -p "$FILE" 2>&1)" || add "luac5.3: $OUT"
    [ "$UPSTREAM" = 1 ] && [[ "$FILE" == */scripts/scenario_* ]] && [ -n "$(added_lines)" ] && add "edited an upstream scenario; copy it to a new scenario file instead (lua-guide)"
    OUT="$(luacheck --no-color --codes --config "$SELF/.luacheckrc" "$FILE" 2>&1)" || add "luacheck:"$'\n'"$OUT"
    BAD_REQUIRE="$(added_lines | grep -nE "require\(\s*[\"'][^\"']*[\"']\s*\)" | grep -vE "\.lua[\"']")"
    [ -n "$BAD_REQUIRE" ] && add "require without .lua (EE needs the extension):"$'\n'"$BAD_REQUIRE"
    if grep -qE 'for\s+_\s*,' "$FILE" && grep -qE '(^|[^A-Za-z0-9_.:])_\(' "$FILE"; then
        add "'_' used as a loop variable in a file that calls _() for translation; name the variable instead"
    fi
    ;;
*.cpp|*.h|*.hpp)
    ADDED="$(added_lines)"
    printf '%s\n' "$ADDED" | grep -q $'\t' && add "tab characters in our lines; use 4 spaces"
    printf '%s\n' "$ADDED" | grep -q '#pragma once' && add "#pragma once; use #ifndef include guards like the rest of the code"
    printf '%s\n' "$ADDED" | grep -qE '(^|[^A-Za-z_])delete\b' && add "'delete' in our lines; game objects use destroy(), GUI elements are owned by their parent (cpp-guide)"
    if [ "$UPSTREAM" = 0 ] && [[ "$FILE" == *.cpp ]] && [ "$REPO" = "$SELF" ]; then
        grep -qF "${FILE#$REPO/}" "$REPO/CMakeLists.txt" || add "new file not listed in src-EmptyEpsilon/CMakeLists.txt; it will not be compiled"
    fi
    # Syntax check with the build's own flags; a header borrows its .cpp's (or a neighbour's) command.
    SRC="$FILE"; [[ "$FILE" != *.cpp ]] && SRC="${FILE%.*}.cpp"
    # compdb, not 'commands': it also lists targets outside the default build, like seabed_check.
    ALL="$(ninja -C "$ROOT/build" -t compdb 2>/dev/null | python3 -c 'import json, sys; print("\n".join(entry["command"] for entry in json.load(sys.stdin)))')"
    CMD="$(printf '%s\n' "$ALL" | grep -F -- " -c $SRC" | head -1)"
    if [ -z "$CMD" ]; then
        NEIGHBOUR="$(printf '%s\n' "$ALL" | grep -F -- " -c $(dirname "$FILE")/" | head -1)"
        if [ -n "$NEIGHBOUR" ] && [ -f "$SRC" ]; then CMD="$(echo "$NEIGHBOUR" | sed -E "s# -c [^ ]+# -c $SRC#")"
        elif [ -n "$NEIGHBOUR" ]; then CMD="$(echo "$NEIGHBOUR" | sed -E "s# -c [^ ]+# -x c++ -c $FILE#")"; fi
    fi
    if [ -n "$CMD" ]; then
        CMD="$(echo "$CMD" | sed -E 's#^.*&& ##; s# -o [^ ]+##; s# -MD##; s# -MT [^ ]+##; s# -MF [^ ]+##; s# -c # -fsyntax-only -fdiagnostics-color=never #')"
        OUT="$(cd "$ROOT/build" && eval "$CMD" 2>&1)"
        [ -n "$OUT" ] && add "compiler (syntax check):"$'\n'"$(printf '%s\n' "$OUT" | head -40)"
    else
        add "no compile command found for $FILE; run submarine/tools/build.sh to check it"
    fi
    ;;
esac

[ -z "$FINDINGS" ] && exit 0
printf 'Style/safety check for %s:\n%s' "$FILE" "$FINDINGS"
exit 1
